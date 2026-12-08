# NodeV: computer vision (pluss::ai::vision). A target of its own, so that the base libraries do not depend on image
# codecs: it is built when libjpeg, libpng and libwebp are found.

find_package(JPEG QUIET)
find_package(PNG QUIET)
find_package(ZLIB QUIET)  # comes with libpng
# libwebp's own package: it knows the name on each system and, for a static build, that libsharpyuv comes with it.
find_package(WebP CONFIG QUIET)

if(NOT (JPEG_FOUND AND PNG_FOUND AND TARGET WebP::webp))
    message(STATUS "pluss_vision is not built: it needs libjpeg, libpng and libwebp")
    return()
endif()

add_library(pluss_vision STATIC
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
target_link_libraries(pluss_vision
    PUBLIC pluss
    PRIVATE JPEG::JPEG PNG::PNG WebP::webp ZLIB::ZLIB
)

add_subdirectory(parity)

add_executable(plussai_train_shapes ${CMAKE_CURRENT_SOURCE_DIR}/../examples/NodeV/train_shapes.cpp)
target_link_libraries(plussai_train_shapes PRIVATE pluss_vision $<TARGET_NAME_IF_EXISTS:PlussMic>)
add_executable(plussai_classify_folder ${CMAKE_CURRENT_SOURCE_DIR}/../examples/NodeV/classify_folder.cpp)
target_link_libraries(plussai_classify_folder PRIVATE pluss_vision $<TARGET_NAME_IF_EXISTS:PlussMic>)

if(BUILD_TESTING)
    find_package(Catch2 3 QUIET)
    if(Catch2_FOUND)
        add_executable(vision_test test/vision_test.cpp)
        target_link_libraries(vision_test PRIVATE pluss_vision $<TARGET_NAME_IF_EXISTS:PlussMic> Catch2::Catch2WithMain)
        add_test(NAME vision_test COMMAND vision_test)
    endif()
endif()
add_executable(plussai_segment_scenes ${CMAKE_CURRENT_SOURCE_DIR}/../examples/NodeV/segment_scenes.cpp)
target_link_libraries(plussai_segment_scenes PRIVATE pluss_vision $<TARGET_NAME_IF_EXISTS:PlussMic>)
add_executable(plussai_train_mnist ${CMAKE_CURRENT_SOURCE_DIR}/../examples/NodeV/train_mnist.cpp)
target_link_libraries(plussai_train_mnist PRIVATE pluss_vision $<TARGET_NAME_IF_EXISTS:PlussMic>)
add_executable(plussai_detect_shapes ${CMAKE_CURRENT_SOURCE_DIR}/../examples/NodeV/detect_shapes.cpp)
target_link_libraries(plussai_detect_shapes PRIVATE pluss_vision $<TARGET_NAME_IF_EXISTS:PlussMic>)
add_executable(plussai_enhance_pictures ${CMAKE_CURRENT_SOURCE_DIR}/../examples/NodeV/enhance_pictures.cpp)
target_link_libraries(plussai_enhance_pictures PRIVATE pluss_vision $<TARGET_NAME_IF_EXISTS:PlussMic>)
