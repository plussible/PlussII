# AI kernels: numerical / low-level components

file(GLOB AI_KERNEL_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp
)

target_sources(pluss PRIVATE ${AI_KERNEL_SOURCES})

if(APPLE)
    enable_language(OBJCXX)
    if(NOT CMAKE_OBJCXX_COMPILE_OBJECT)
        set(CMAKE_OBJCXX_COMPILE_OBJECT
            "<CMAKE_OBJCXX_COMPILER> <DEFINES> <INCLUDES> <FLAGS> -x objective-c++ -o <OBJECT> -c <SOURCE>")
    endif()
    target_sources(pluss PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/mps_rnn.mm
        ${CMAKE_CURRENT_SOURCE_DIR}/mps_conv.mm
        ${CMAKE_CURRENT_SOURCE_DIR}/mps_axis_pass.mm
    )
    target_compile_options(pluss PRIVATE $<$<COMPILE_LANGUAGE:OBJCXX>:-fobjc-arc>)
endif()

target_include_directories(pluss PRIVATE
    ${PROJECT_SOURCE_DIR}/include
)

# The CUDA passes of resampling and padding are compiled on their own, with the CUDA compiler, and their objects become
# part of pluss.
if(PLUSSQIT_CUDA_EMULATION)
    set_source_files_properties(${CMAKE_CURRENT_SOURCE_DIR}/cuda/axis_pass.cu TARGET_DIRECTORY pluss PROPERTIES LANGUAGE CXX COMPILE_OPTIONS "-xc++")
    target_sources(pluss PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/cuda/axis_pass.cu)
    target_include_directories(pluss PRIVATE ${PROJECT_SOURCE_DIR}/PlussQit/tools/cuda_emulation)
    target_compile_definitions(pluss PRIVATE PLUSS_NODEK_CUDA=1)
elseif(PLUSSQIT_ENABLE_CUDA)
    find_package(CUDAToolkit QUIET)
    if(CUDAToolkit_FOUND)
        enable_language(CUDA)
        add_library(pluss_nodek_cuda OBJECT ${CMAKE_CURRENT_SOURCE_DIR}/cuda/axis_pass.cu)
        set_target_properties(pluss_nodek_cuda PROPERTIES CUDA_STANDARD 20 CUDA_STANDARD_REQUIRED ON)
        target_link_libraries(pluss_nodek_cuda PRIVATE CUDA::cudart PlussQit::CodeM)
        target_compile_options(pluss_nodek_cuda PRIVATE --expt-extended-lambda)
        target_compile_definitions(pluss PRIVATE PLUSS_NODEK_CUDA=1)
        target_sources(pluss PRIVATE $<TARGET_OBJECTS:pluss_nodek_cuda>)
    endif()
endif()
