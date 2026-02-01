cmake_minimum_required(VERSION 3.16)
project(CustomSpeedPortal)

add_subdirectory(vendor/geode)
geode_mod(
    CustomSpeedPortal
    VERSION 1.0.0
    FILES src/main.cpp
)
