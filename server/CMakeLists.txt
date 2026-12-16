# kfchess_server.mjs + kfchess_server.wasm: OnlineRoom behind a C API,
# loaded by worker/src/Room.ts. Built only with Emscripten.
add_executable(kfchess_server src/RoomApi.cpp)
target_link_libraries(kfchess_server PRIVATE kfchess_core)
set_target_properties(kfchess_server PROPERTIES SUFFIX ".mjs")

target_compile_options(kfchess_server PRIVATE -Wall -Wextra -Wpedantic -Wconversion)

# Workers forbid eval and have no file system; the Worker hands over the
# compiled .wasm itself (see instantiateWasm in Room.ts).
target_link_options(kfchess_server PRIVATE
    -sMODULARIZE=1
    -sEXPORT_ES6=1
    -sENVIRONMENT=web
    -sFILESYSTEM=0
    -sDYNAMIC_EXECUTION=0
    -sASSERTIONS=0  # its runtime checks take a Worker (which has `process`) for Node
    -sALLOW_MEMORY_GROWTH=1
    "-sEXPORTED_FUNCTIONS=_kf_room_new,_kf_room_free,_kf_room_join,_kf_room_is_empty,_kf_join_error,_kf_room_leave,_kf_room_receive,_kf_room_advance,_kf_room_next_event_ms,_kf_room_take_outbox"
    "-sEXPORTED_RUNTIME_METHODS=cwrap"
)
