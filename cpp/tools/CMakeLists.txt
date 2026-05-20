
add_executable(ion-mqtt mqtt.cpp)
target_link_libraries(ion-mqtt PRIVATE ion)
install(TARGETS ion-mqtt DESTINATION bin)

add_executable(ion-terminal terminal.cpp)
target_link_libraries(ion-terminal PRIVATE ion)
install(TARGETS ion-terminal DESTINATION bin)
