add_library(ECS STATIC)

target_sources(ECS
        PRIVATE
        PUBLIC
        FILE_SET CXX_MODULES FILES
        EntityManager.cppm
        FILE_SET HEADERS
        BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}
        FILES
)

target_link_libraries(ECS PRIVATE CompileFlagsAllShitTogether)
target_link_libraries(ECS PRIVATE Core)