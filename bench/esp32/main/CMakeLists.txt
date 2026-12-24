# Repository root, unless the project was copied somewhere else
if(DEFINED ENV{SPARSEXML_DIR})
  set(ROOT $ENV{SPARSEXML_DIR})
else()
  get_filename_component(ROOT ${CMAKE_CURRENT_LIST_DIR}/../../.. ABSOLUTE)
endif()
set(DATA ${ROOT}/test-data)
# A checkout of https://github.com/leethomason/tinyxml2
set(TINYXML2 $ENV{TINYXML2_DIR})

idf_component_register(
  SRCS main.cpp news.cpp news_sparsexml.cpp news_expat.cpp news_tinyxml2.cpp
       ${ROOT}/sparsexml.c ${DATA}/schema_sensor.c ${TINYXML2}/tinyxml2.cpp
  INCLUDE_DIRS . ${ROOT} ${DATA} ${TINYXML2}
  EMBED_TXTFILES ${DATA}/schema-sensor.xml ${CMAKE_BINARY_DIR}/feed.xml
  EMBED_FILES ${DATA}/schema-sensor-strict.exi ${DATA}/schema-sensor-none.exi
  REQUIRES esp_timer esp_driver_gpio)

if(NOT CMAKE_BUILD_EARLY_EXPANSION)
  # The feed to read: FEED_XML, or a small sample
  set(FEED $ENV{FEED_XML})
  if(NOT FEED)
    set(FEED ${DATA}/test-rss.xml)
  endif()
  configure_file(${FEED} ${CMAKE_BINARY_DIR}/feed.xml COPYONLY)

  if(NEWS_ONLY)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE NEWS_ONLY=${NEWS_ONLY} SXML_NO_EXI)
  else()
    target_compile_definitions(${COMPONENT_LIB} PRIVATE SXML_EXI_SCHEMA)
  endif()
endif()
