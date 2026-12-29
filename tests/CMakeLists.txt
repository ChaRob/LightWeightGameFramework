add_executable(InputSystemTests Unit/InputSystemTests.cpp)
target_link_libraries(InputSystemTests PRIVATE LWGF::Framework)
add_test(NAME InputSystemTests COMMAND InputSystemTests)

add_executable(InputMemoryTests Unit/InputMemoryTests.cpp)
target_link_libraries(InputMemoryTests PRIVATE LWGF::Framework)
add_test(NAME InputMemoryTests COMMAND InputMemoryTests)

# Interactive only. Never register this target with CTest.
add_executable(InputManualTests Manual/InputManualTests.cpp)
target_link_libraries(InputManualTests PRIVATE LWGF::Framework lwgf_glad)
