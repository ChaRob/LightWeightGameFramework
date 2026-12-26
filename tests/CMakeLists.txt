add_executable(InputSystemTests Unit/InputSystemTests.cpp)
target_link_libraries(InputSystemTests PRIVATE LWGF::Framework)
add_test(NAME InputSystemTests COMMAND InputSystemTests)
