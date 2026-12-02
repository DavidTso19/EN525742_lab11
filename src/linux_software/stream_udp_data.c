// Lab 11
// Some code generated with AI.

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include <sys/mman.h> 
#include <fcntl.h> 
#define _BSD_SOURCE

// UDP Packet Sending Constants
#define UDP_PORT 25344
#define PACKET_SIZE 1028
#define NUM_SAMPLES 256

// UDP global variables
static int sock = -1;
static struct sockaddr_in dest; // Used to store info about destination computer.

// Radio peripheral register offsets
#define RADIO_TUNER_FAKE_ADC_PINC_OFFSET 0
#define RADIO_TUNER_TUNER_PINC_OFFSET 1
#define RADIO_TUNER_CONTROL_REG_OFFSET 2
#define RADIO_TUNER_TIMER_REG_OFFSET 3
#define RADIO_PERIPH_ADDRESS 0x43c00000

// AXI FIFO register offsets
// See "AXI4-Stream FIFO v4.3 LogiCORE IP Product Guide" for register details.
#define AXI_FIFO_RDFO_OFFSET (0x1c / 4) // Receive Data FIFO Occupancy Register (i.e. FIFO count register)
#define AXI_FIFO_RDFD_OFFSET (0x20 / 4) // Receive Data FIFO Data Read Port
#define AXI_FIFO_ISR_OFFSET (0x00 / 4) // Status Register
#define AXI_FIFO_ADDRESS 0x43c10000

// Initialize UDP socket and destination
int udp_init(const char *dest_ip)
{
    // Create UDP socket
    sock = socket(AF_INET, SOCK_DGRAM, 0);

    if (sock < 0) {
        perror("socket");
        return -1;
    }

    // Configure destination
    memset(&dest, 0, sizeof(dest)); // Clear the struct by setting everything to zero.

    dest.sin_family = AF_INET; // Tells Linux we're using IPv4.
    dest.sin_port = htons(UDP_PORT); // Sets destination port to 25344 per Lab 11 UDP Data Format.

    // Convert human-readable IP address into binary form.
    // Needed so Linux can use the destination address.
    if (inet_pton(AF_INET, dest_ip, &dest.sin_addr) != 1) {
        printf("Invalid IP address\n");
        udp_close();
        return -1;
    }

    return 0;
}

// Build and send one UDP packet
int udp_send(uint32_t counter, const int16_t *I, const int16_t *Q)
{
    // Packet buffer
    uint8_t packet[PACKET_SIZE];

    // First 4 bytes are packet counter
    memcpy(packet, &counter, 4);

    // Copy 256 complex samples into packet
    for (int i = 0; i < NUM_SAMPLES; i++) {
        memcpy(&packet[4 + i * 4], &I[i], 2);
        memcpy(&packet[4 + i * 4 + 2], &Q[i], 2);
    }

    // Send packet
    ssize_t sent = sendto(
        sock, // Which UDP socket to use
        packet, // Data to send
        PACKET_SIZE, // Number of bytes to send
        0, // No special sending flags
        (struct sockaddr *)&dest, // Destination IP and port
        sizeof(dest) // Size of destination struct
    );

    if (sent != PACKET_SIZE) {
        perror("sendto");
        return -1;
    }

    return 0;
}

// Close UDP socket
void udp_close(void)
{
    if (sock >= 0) {
        close(sock);
        sock = -1;
    }
}

// the below code uses a device called /dev/mem to get a pointer to a physical
// address.  We will use this pointer to read/write the custom peripheral
volatile unsigned int * get_a_pointer(unsigned int phys_addr)
{
	int mem_fd = open("/dev/mem", O_RDWR | O_SYNC);
    if (mem_fd < 0)
    {
        perror("Failed to open /dev/mem");
        return NULL;
    }
	void *map_base = mmap(0, 4096, PROT_READ | PROT_WRITE, MAP_SHARED, mem_fd, phys_addr);
    close(mem_fd);
    if (map_base == MAP_FAILED)
    {
        perror("Failed to map peripheral memory");
        return NULL;
    }
	volatile unsigned int *radio_base = (volatile unsigned int *)map_base;
	return (radio_base);
}

uint32_t read_word_from_fifo(volatile unsigned int *axi_fifo)
{
    // Read the receive occupancy register to check
    // if there's something to read in the FIFO.
    uint32_t receive_occupancy_reg = (*(axi_fifo+AXI_FIFO_RDFO_OFFSET)) & 0x1FFFF; // Mask off upper bits since value only in bits 16-0.

    // Keep checking the occupancy register until
    // there's valid data to read from the FIFO.
    while (receive_occupancy_reg==0)
    {
        receive_occupancy_reg = (*(axi_fifo+AXI_FIFO_RDFO_OFFSET)) & 0x1FFFF;
    }

    // Perform a read from the FIFO.
    return *(axi_fifo+AXI_FIFO_RDFD_OFFSET);
}

int fifo_read_packet(volatile unsigned int *axi_fifo, int16_t *I, int16_t *Q)
{
    for (int i = 0; i < NUM_SAMPLES; i++)
    {
        // Read one 32-bit word from FIFO
        uint32_t data = read_word_from_fifo(axi_fifo);

        // Extract I and Q components
        Q[i] = (int16_t)(data >> 16);
        I[i] = (int16_t)(data & 0xFFFF);
    }

    return 0;
}

int main(int argc, char *argv[])
{
    printf("\n\rLab 11 David Tso - Stream UDP Data\n\r");
    // Show usage and quit if user does not provide 1 argument.
    if (argc != 2) {
        printf("Usage: %s <destination_ip>\n", argv[0]);
        printf("Example: %s 192.168.1.23\n", argv[0]);
        return -1;
    }
    
    // first, get a pointer to the peripheral base address using /dev/mem and the function mmap
    volatile unsigned int *my_periph = get_a_pointer(RADIO_PERIPH_ADDRESS);
    volatile unsigned int *axi_fifo = get_a_pointer(AXI_FIFO_ADDRESS);
    if (my_periph == NULL || axi_fifo == NULL)
    {
        printf("Failed to initialize peripherals.\n");
        return 1;
    }

    int16_t I[NUM_SAMPLES];
    int16_t Q[NUM_SAMPLES];

    uint32_t packet_counter = 0;

    // Initialize UDP socket
    if (udp_init(argv[1]) != 0)
    {
        return 1;
    }

    // Continuously read and send packets
    while (1)
    {
        // Read 256 complex samples from FIFO
        fifo_read_packet(axi_fifo, I, Q);

        // Build and send UDP packet
        if (udp_send(packet_counter, I, Q) != 0)
        {
            break;
        }

        packet_counter++;
    }

    // Cleanup
    udp_close();

    // Release the peripherals we mapped in beginning.
    munmap((void *)my_periph, 4096);
    munmap((void *)axi_fifo, 4096);

    printf("Finished\n");
    return 0;
}