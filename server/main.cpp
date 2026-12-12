// the always-on matchmaker. same code the game uses for --lobby (code/lobby.h), built for linux.
// build: g++ -O2 -std=c++20 server/main.cpp -o rewinders-lobby
#include "../code/lobby.h"
#include <chrono>
#include <thread>
#include <cstdio>
#include <cstddef>

int main() {
    net::Lobby lobby;
    if (!lobby.sock.open(net::LOBBY_PORT, false)) { fprintf(stderr, "couldn't open UDP %d, is one already running?\n", net::LOBBY_PORT); return 1; }
    printf("rewinders matchmaker listening on UDP %d\n", net::LOBBY_PORT); fflush(stdout);
    const auto start = std::chrono::steady_clock::now();
    size_t had = (size_t)-1;
    for (;;) {
        const double now = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
        lobby.step(now);
        if (lobby.rows.size() != had) { had = lobby.rows.size(); printf("%zu open matches\n", had); fflush(stdout); }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
}
