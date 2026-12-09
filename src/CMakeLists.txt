# Ядро: логика без сети и без GUI (покрывается тестами, нужен только Qt Core).
add_library(vinyl_core STATIC
    core/record.hpp core/record.cpp
    core/catalog.hpp core/catalog.cpp
    core/storage.hpp core/storage.cpp
    core/protocol.hpp core/protocol.cpp
    core/command_handler.hpp core/command_handler.cpp
    core/record_table_model.hpp core/record_table_model.cpp
)
target_include_directories(vinyl_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/core)
target_link_libraries(vinyl_core PUBLIC Qt6::Core)

# Сетевой слой: сервер, клиентское соединение, MusicBrainz.
add_library(vinyl_net STATIC
    net/metadata_provider.hpp
    net/musicbrainz_provider.hpp net/musicbrainz_provider.cpp
    net/server.hpp net/server.cpp
    net/client_connection.hpp net/client_connection.cpp
)
target_include_directories(vinyl_net PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/net)
target_link_libraries(vinyl_net PUBLIC vinyl_core Qt6::Network)
