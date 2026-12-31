#pragma once
#include "CodeM/core/SeriesSlim.h"

namespace pluss::codem::native::cpu {
Series masked_select(const Series& a,const Series& mask);
}
