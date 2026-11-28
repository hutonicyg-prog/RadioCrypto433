cmake_minimum_required(VERSION 3.17)
project(RadioCrypto433 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include_directories(include)

# --- Crypto module ---
add_library(crypto
    src/crypto/chacha20.cpp
    src/crypto/kness.cpp
    src/crypto/radio_cipher.cpp
    src/crypto/crypto_engine.cpp
)

# --- Protocol module ---
add_library(protocol
    src/protocol/packet.cpp
)

# --- Radio module ---
add_library(radio
    src/radio/radio_interface.cpp
    src/radio/mock_radio.cpp
)

# --- Application modules ---
add_library(transmitter
    src/transmitter.cpp
)

add_library(receiver
    src/receiver.cpp
)

add_library(encoder
    src/encoder.cpp
)

# --- Main executable ---
add_executable(radio_crypto_app src/main.cpp)

target_link_libraries(radio_crypto_app
    PRIVATE crypto protocol radio transmitter receiver encoder
)

# Enable warnings
if(MSVC)
    target_compile_options(radio_crypto_app PRIVATE /W4)
else()
    target_compile_options(radio_crypto_app PRIVATE -Wall -Wextra -Wpedantic)
endif()

# --- Tests ---
add_executable(run_tests tests/test_crypto.cpp)
target_link_libraries(run_tests PRIVATE crypto protocol encoder)

if(MSVC)
    target_compile_options(run_tests PRIVATE /W4 /utf-8)
else()
    target_compile_options(run_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
