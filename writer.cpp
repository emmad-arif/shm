#include <iostream>
#include <chrono>
#include <thread>
#include <csignal>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <cstring>
#include <cerrno>

struct SharedData {
    double price;
};

static const char* SHM_NAME = "/btc_price_shm";
static bool keep_running = true;

void handle_sigint(int) {
    keep_running = false;
}

int main() {
    std::signal(SIGINT, handle_sigint);

    int fd = shm_open(SHM_NAME, O_CREAT | O_RDWR, 0666);
    if (fd == -1) {
        std::cerr << "shm_open failed: " << std::strerror(errno) << std::endl;
        return 1;
    }

    if (ftruncate(fd, sizeof(SharedData)) == -1) {
        std::cerr << "ftruncate failed: " << std::strerror(errno) << std::endl;
        close(fd);
        return 1;
    }

    void* addr = mmap(nullptr, sizeof(SharedData),
                      PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (addr == MAP_FAILED) {
        std::cerr << "mmap failed: " << std::strerror(errno) << std::endl;
        close(fd);
        return 1;
    }

    SharedData* data = static_cast<SharedData*>(addr);

    data->price = 60000.0;

    std::cout << "Writer started.\n";

    double price = data->price;
    while (keep_running) {
        price += 10.0;

        data->price = price;

        std::cout << "Writer: BTC price = " << price << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    std::cout << "cleaning up.\n";

    munmap(addr, sizeof(SharedData));
    close(fd);

    shm_unlink(SHM_NAME);

    return 0;
}
