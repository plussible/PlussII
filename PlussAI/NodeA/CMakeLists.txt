# NodeA: audio (pluss::ai::sonic). A target of its own, like NodeV, so that codecs added later do not become
# dependencies of the base libraries.
add_library(pluss_sonic STATIC
    augment/convolve.cpp
    augment/fade.cpp
    augment/gain.cpp
    augment/mask.cpp
    augment/noise.cpp
    datasets/audio_folder.cpp
    datasets/speech_folder.cpp
    features/decibels.cpp
    features/deltas.cpp
    features/lfcc.cpp
    features/loudness.cpp
    features/mel.cpp
    features/mfcc.cpp
    features/pitch.cpp
    features/spectrogram.cpp
    features/voice.cpp
    filters/biquad.cpp
    filters/emphasis.cpp
    filters/lfilter.cpp
    io/riff.cpp
    io/wav_read.cpp
    io/wav_write.cpp
    metrics/signal.cpp
    models/classifier.cpp
    models/front_end.cpp
    models/recognizer.cpp
    synthesis/griffin_lim.cpp
    synthesis/inverse_mel.cpp
    synthesis/inverse_spectrogram.cpp
    text/alphabet.cpp
    text/decode.cpp
    text/errors.cpp
    transforms/mulaw.cpp
    transforms/pitch.cpp
    transforms/resample.cpp
    transforms/speed.cpp
    transforms/stretch.cpp
)
# Ice's training code, which the audio models build on, uses DataFrame.
target_link_libraries(pluss_sonic PUBLIC pluss $<TARGET_NAME_IF_EXISTS:PlussMic>)

add_subdirectory(parity)

foreach(example audio_tour classify_sounds transcribe_words)
    add_executable(plussai_${example} ${CMAKE_CURRENT_SOURCE_DIR}/../examples/NodeA/${example}.cpp)
    target_link_libraries(plussai_${example} PRIVATE pluss_sonic)
endforeach()

# One program per API reference example; docs/sphinx/render_examples.py builds and runs them.
file(GLOB_RECURSE reference_examples CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/../examples/NodeA/reference/*.cpp)
foreach(source ${reference_examples})
    file(RELATIVE_PATH name ${CMAKE_CURRENT_SOURCE_DIR}/../examples/NodeA/reference ${source})
    string(REGEX REPLACE "\\.cpp$" "" name ${name})
    string(REPLACE "/" "_" name ${name})
    add_executable(plussai_ref_${name} EXCLUDE_FROM_ALL ${source})
    target_link_libraries(plussai_ref_${name} PRIVATE pluss_sonic)
endforeach()

file(GLOB guide_examples CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/../examples/NodeA/guide/*.cpp)
foreach(source ${guide_examples})
    get_filename_component(name ${source} NAME_WE)
    add_executable(plussai_ref_guide_${name} EXCLUDE_FROM_ALL ${source})
    target_link_libraries(plussai_ref_guide_${name} PRIVATE pluss_sonic)
endforeach()

if(BUILD_TESTING)
    find_package(Catch2 3 QUIET)
    if(Catch2_FOUND)
        add_executable(sonic_test test/sonic_test.cpp)
        target_link_libraries(sonic_test PRIVATE pluss_sonic Catch2::Catch2WithMain)
        add_test(NAME sonic_test COMMAND sonic_test)
    endif()
endif()
