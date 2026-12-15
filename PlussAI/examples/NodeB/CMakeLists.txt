set(NODEB_EXAMPLES
  nodeb_chord_corpus_demo
  nodeb_chord_incremental_demo
  nodeb_chord_embeddings_demo
  nodeb_chord_filters_demo
  nodeb_textcat_mvp
  nodeb_linguistics_overview_demo
  nodeb_sentiment_end_to_end
  nodeb_tagger_sequence_end_to_end
  nodeb_ner_end_to_end
  nodeb_embed_end_to_end
  nodeb_contextual_generation_end_to_end
  nodeb_vectorize_end_to_end
  nodeb_full_nlp_workflow_demo
  nodeb_docs_reference
  nodeb_core_docs_reference
  nodeb_tasks_docs_reference
  nodeb_embed_docs_reference
)

foreach(demo ${NODEB_EXAMPLES})
  add_executable(plussai_${demo}
    ${demo}.cpp
  )
  target_link_libraries(plussai_${demo} PRIVATE pluss)
  target_compile_features(plussai_${demo} PRIVATE cxx_std_20)
endforeach()

# Programs shown in the API reference and the user guide.
foreach(kind reference guide)
  file(GLOB_RECURSE pages CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/${kind}/*.cpp)
  foreach(page ${pages})
    file(RELATIVE_PATH name ${CMAKE_CURRENT_SOURCE_DIR}/${kind} ${page})
    string(REGEX REPLACE "\\.cpp$" "" name ${name})
    string(REPLACE "/" "_" name ${name})
    if(kind STREQUAL "reference")
      set(target plussai_ref_${name})
    else()
      set(target plussai_ref_guide_${name})
    endif()
    add_executable(${target} EXCLUDE_FROM_ALL ${page})
    target_link_libraries(${target} PRIVATE pluss)
    target_compile_features(${target} PRIVATE cxx_std_20)
  endforeach()
endforeach()
