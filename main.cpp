#include <atomic>
#include <array>
#include <iostream>
#include <cstddef>
#include <thread>
#include <chrono>

constexpr std::size_t NUM_ARRAYS = 4;
constexpr std::size_t ARR_SIZE = 8;

struct HardwareInterface
{
	std::array<std::byte, ARR_SIZE> receiveBuffer;
	std::atomic<bool> flag;
};

constexpr std::array<std::array<std::byte, ARR_SIZE>, NUM_ARRAYS> MESSAGE_POOL =
{{
	{ std::byte{0x01}, std::byte{0x23}, std::byte{0x45}, std::byte{0x67}, std::byte{0x89}, std::byte{0xab}, std::byte{0xcd}, std::byte{0xef} },
	{ std::byte{0x01}, std::byte{0x23}, std::byte{0x45}, std::byte{0x67}, std::byte{0x89}, std::byte{0xab}, std::byte{0xcd}, std::byte{0xef} },
	{ std::byte{0x01}, std::byte{0x23}, std::byte{0x45}, std::byte{0x67}, std::byte{0x89}, std::byte{0xab}, std::byte{0xcd}, std::byte{0xef} },
	{ std::byte{0x01}, std::byte{0x23}, std::byte{0x45}, std::byte{0x67}, std::byte{0x89}, std::byte{0xab}, std::byte{0xcd}, std::byte{0xef} }
}};

void messageProcessor(const uint64_t& message)
{
	std::cout << "Receiver - new message: " << message << std::endl;
}

void hardwareLayer(HardwareInterface& hardwareInterface)
{
	constexpr std::size_t CHECK_LAST_MSG_READ_MS = 5;
	constexpr std::size_t SEND_RATE_MS = 1000;
	uint64_t counter = 0;

	while (true)
	{
		while (hardwareInterface.flag.load(std::memory_order_acquire))
		{
			// New message already sent - not read yet
			std::this_thread::sleep_for(std::chrono::milliseconds(CHECK_LAST_MSG_READ_MS));
		}

		uint64_t newMessage = ++counter;

		std::memcpy(hardwareInterface.receiveBuffer.data(), &newMessage, sizeof(newMessage));

		hardwareInterface.flag.store(true, std::memory_order_release);
		std::this_thread::sleep_for(std::chrono::milliseconds(SEND_RATE_MS));
	}
}

void processLayer(HardwareInterface& hardwareInterface)
{
	constexpr std::size_t POLL_RATE_MS = 10;

	while (true)
	{
		while (!hardwareInterface.flag.load(std::memory_order_acquire))
		{
			// New message not available
			std::this_thread::sleep_for(std::chrono::milliseconds(POLL_RATE_MS));
		}

		uint64_t message;

		std::memcpy(&message, hardwareInterface.receiveBuffer.data(), sizeof(message));

		messageProcessor(message);

		hardwareInterface.flag.store(false, std::memory_order_release);
	}
}

int main()
{
	HardwareInterface hardwareInterface;

	std::thread tx(hardwareLayer, std::ref(hardwareInterface));
	std::thread rx(processLayer, std::ref(hardwareInterface));

	tx.join();
	rx.join();

	return 0;
}