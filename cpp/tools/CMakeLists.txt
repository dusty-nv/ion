
add_executable(ion-mqtt mqtt.cpp)
target_link_libraries(ion-mqtt PRIVATE ion)
install(TARGETS ion-mqtt DESTINATION bin)
