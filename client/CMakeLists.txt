add_executable(vinyl_client
    main.cpp
    record_dialog.hpp record_dialog.cpp
    main_window.hpp main_window.cpp
)
target_link_libraries(vinyl_client PRIVATE vinyl_net Qt6::Widgets)
