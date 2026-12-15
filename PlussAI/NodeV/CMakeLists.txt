# NodeV: computer vision (pluss::ai::insight). A target of its own, so that the base libraries do not depend on image
# codecs: it is built when libjpeg, libpng and libwebp are found.

find_package(JPEG QUIET)
find_package(PNG QUIET)
find_package(ZLIB QUIET)  # comes with libpng
# libwebp's own package: it knows the name on each system and, for a static build, that libsharpyuv comes with it.
find_package(WebP CONFIG QUIET)

if(NOT (JPEG_FOUND AND PNG_FOUND AND TARGET WebP::webp))
    message(STATUS "pluss_insight is not built: it needs libjpeg, libpng and libwebp")
    return()
endif()

add_library(pluss_insight STATIC
    datasets/detection.cpp
    datasets/image_folder.cpp
    io/gif.cpp
    io/image_io.cpp
    io/jpeg.cpp
    io/png.cpp
    io/tiff.cpp
    io/webp.cpp
    models/detector.cpp
    ops/boxes.cpp
    ops/components.cpp
    ops/metrics.cpp
    ops/nms.cpp
    ops/quality.cpp
    transforms/color.cpp
    transforms/convert.cpp
    transforms/draw.cpp
    transforms/geometry.cpp
    transforms/random.cpp
)
target_link_libraries(pluss_insight
    PUBLIC pluss
    PRIVATE JPEG::JPEG PNG::PNG WebP::webp ZLIB::ZLIB
)

add_subdirectory(parity)

add_executable(plussai_train_shapes ${CMAKE_CURRENT_SOURCE_DIR}/../examples/NodeV/train_shapes.cpp)
target_link_libraries(plussai_train_shapes PRIVATE pluss_insight $<TARGET_NAME_IF_EXISTS:PlussMic>)
add_executable(plussai_classify_folder ${CMAKE_CURRENT_SOURCE_DIR}/../examples/NodeV/classify_folder.cpp)
target_link_libraries(plussai_classify_folder PRIVATE pluss_insight $<TARGET_NAME_IF_EXISTS:PlussMic>)

# One program per API reference example; docs/sphinx/render_examples.py builds and runs them.
file(GLOB_RECURSE reference_examples CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/../examples/NodeV/reference/*.cpp)
foreach(source ${reference_examples})
    file(RELATIVE_PATH name ${CMAKE_CURRENT_SOURCE_DIR}/../examples/NodeV/reference ${source})
    string(REGEX REPLACE "\\.cpp$" "" name ${name})
    string(REPLACE "/" "_" name ${name})
    add_executable(plussai_ref_insight_${name} EXCLUDE_FROM_ALL ${source})
    target_link_libraries(plussai_ref_insight_${name} PRIVATE pluss_insight)
endforeach()

file(GLOB guide_examples CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/../examples/NodeV/guide/*.cpp)
foreach(source ${guide_examples})
    get_filename_component(name ${source} NAME_WE)
    add_executable(plussai_ref_insight_guide_${name} EXCLUDE_FROM_ALL ${source})
    target_link_libraries(plussai_ref_insight_guide_${name} PRIVATE pluss_insight)
endforeach()

if(BUILD_TESTING)
    find_package(Catch2 3 QUIET)
    if(Catch2_FOUND)
        add_executable(insight_test test/insight_test.cpp)
        target_link_libraries(insight_test PRIVATE pluss_insight $<TARGET_NAME_IF_EXISTS:PlussMic> Catch2::Catch2WithMain)
        add_test(NAME insight_test COMMAND insight_test)
    endif()
endif()
add_executable(plussai_segment_scenes ${CMAKE_CURRENT_SOURCE_DIR}/../examples/NodeV/segment_scenes.cpp)
target_link_libraries(plussai_segment_scenes PRIVATE pluss_insight $<TARGET_NAME_IF_EXISTS:PlussMic>)
add_executable(plussai_train_mnist ${CMAKE_CURRENT_SOURCE_DIR}/../examples/NodeV/train_mnist.cpp)
target_link_libraries(plussai_train_mnist PRIVATE pluss_insight $<TARGET_NAME_IF_EXISTS:PlussMic>)
add_executable(plussai_detect_shapes ${CMAKE_CURRENT_SOURCE_DIR}/../examples/NodeV/detect_shapes.cpp)
target_link_libraries(plussai_detect_shapes PRIVATE pluss_insight $<TARGET_NAME_IF_EXISTS:PlussMic>)
add_executable(plussai_enhance_pictures ${CMAKE_CURRENT_SOURCE_DIR}/../examples/NodeV/enhance_pictures.cpp)
target_link_libraries(plussai_enhance_pictures PRIVATE pluss_insight $<TARGET_NAME_IF_EXISTS:PlussMic>)
