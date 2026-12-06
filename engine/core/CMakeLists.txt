add_library(Core STATIC)

target_sources(Core
        PRIVATE
        diagnostic/log.cpp
        diagnostic/assert.cpp
        PUBLIC
        FILE_SET CXX_MODULES FILES
        diagnostic/log.cppm
        diagnostic/last_error.cppm
        Singleton.cppm
        containers/SparseSet.cppm
        #containers/RingBuffer.cppm
        types.cppm
        utils.cppm
        FILE_SET HEADERS
        BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}
        FILES diagnostic/assert.hpp
)

target_link_libraries(Core PRIVATE CompileFlagsAllShitTogether)