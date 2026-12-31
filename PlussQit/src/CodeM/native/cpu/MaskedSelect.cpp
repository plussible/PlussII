#include "MaskedSelect.h"
#include "CodeM/core/Errors.h"
#include "CodeM/core/SeriesSlim.h"
#include "CodeM/core/ScalarType.h"
#include "CodeM/core/SeriesIterator.h"

#include <vector>
#include <cstring>

namespace pluss::codem::native::cpu {

static std::vector<std::int64_t> expand_strides(std::span<const std::int64_t> sizes,
                                                std::span<const std::int64_t> strides,
                                                std::span<const std::int64_t> out_shape) {
  const std::size_t n = out_shape.size();
  const std::size_t m = sizes.size();
  std::vector<std::int64_t> out_strides(n, 0);
  for (std::size_t i = 0; i < n; ++i) {
    const std::size_t oi = n - 1 - i;
    const std::size_t si = (i < m) ? (m - 1 - i) : static_cast<std::size_t>(-1);

    const std::int64_t osz = out_shape[oi];
    const std::int64_t ssz = (i < m) ? sizes[si] : 1;

    if (ssz == 1 && osz != 1) out_strides[oi] = 0;
    else if (ssz == osz) out_strides[oi] = (i < m) ? strides[si] : 0;
    else throw_error("masked_select: mask not broadcastable");
  }
  return out_strides;
}

// Count independent blocks, prefix their lengths and compact into disjoint
// output ranges. This preserves input order regardless of scheduling.
Series masked_select(const Series& a,const Series& mask) {
  PLUSS_CHECK(a.defined() && mask.defined() && mask.scalar_type()==ScalarType::Bool,
              "masked_select: expected a defined input and boolean mask");
  const auto shape=SeriesIterator::broadcast_shape(a.sizes(),mask.sizes());
  const auto n=compute_numel(shape);
  if (!n) return pluss::codem::factory::empty({0},a.scalar_type(),a.platform());
  const auto sa=expand_strides(a.sizes(),a.strides(),shape);
  const auto sm=expand_strides(mask.sizes(),mask.strides(),shape);
  const std::byte* src=a.raw_data();
  const auto* bits=reinterpret_cast<const std::uint8_t*>(mask.raw_data());
  const bool dense=a.is_contiguous() && mask.is_contiguous() && n==a.numel() && n==mask.numel();
  constexpr std::int64_t block=32768;
  const auto blocks=1+(n-1)/block;
  std::vector<std::int64_t> prefix(blocks+1);
  auto visit=[&](std::int64_t b,auto run) {
    auto i=b*block;
    const auto end=i+std::min(block,n-i);
    if (dense) { run(i,i,end-i,1,1); return; }
    while (i<end) {
      auto rest=i;
      std::int64_t x=0,m=0,len=end-i;
      for (auto d=shape.size();d-->0;) {
        const auto j=rest%shape[d];
        rest/=shape[d];
        if (d==shape.size()-1) len=std::min(len,shape[d]-j);
        x+=j*sa[d];
        m+=j*sm[d];
      }
      run(x,m,len,sa.back(),sm.back());
      i+=len;
    }
  };
  pluss::msharp::parallel_for(0,blocks,1,[&](auto first,auto end) {
    for (auto b=first;b<end;++b) {
      std::int64_t count=0;
      visit(b,[&](auto,auto m,auto len,auto,auto stride) {
        if (!stride) count+=bits[m]?len:0;
        else for (std::int64_t j=0;j<len;++j) count+=bits[m+j*stride]!=0;
      });
      prefix[b+1]=count;
    }
  });
  for (std::int64_t i=1;i<=blocks;++i) prefix[i]+=prefix[i-1];
  auto out=pluss::codem::factory::empty({prefix.back()},a.scalar_type(),a.platform());
  if (!prefix.back()) return out;
  auto* dst=static_cast<std::byte*>(out.raw_mutable_data());
  const auto bytes=a.dtype().itemsize;
  pluss::msharp::parallel_for(0,blocks,1,[&](auto first,auto end) {
    for (auto b=first;b<end;++b) {
      auto next=prefix[b];
      const auto count=prefix[b+1]-next;
      if (!count) continue;
      if (dense && count==std::min(block,n-b*block)) {
        std::memcpy(dst+next*bytes,src+b*block*bytes,count*bytes);
        continue;
      }
      visit(b,[&](auto x,auto m,auto len,auto sx,auto ms) {
        for (std::int64_t j=0;j<len;++j)
          if (bits[m+j*ms]) std::memcpy(dst+next++*bytes,src+(x+j*sx)*bytes,bytes);
      });
    }
  });
  return out;
}
} // namespace pluss::codem::native::cpu
