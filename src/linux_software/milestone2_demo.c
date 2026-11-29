// Milestone 2 Demo

#include <stdio.h>
#include <sys/mman.h> 
#include <fcntl.h> 
#include <unistd.h>
#include <stdint.h>
#define _BSD_SOURCE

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

void radioTuner_tuneRadio(volatile unsigned int *ptrToRadio, float tune_frequency)
{
	float pinc = (-1.0*tune_frequency)*(float)(1<<27)/125.0e6;
	*(ptrToRadio+RADIO_TUNER_TUNER_PINC_OFFSET)=(int)pinc;
}

void radioTuner_setAdcFreq(volatile unsigned int* ptrToRadio, float freq)
{
	float pinc = freq*(float)(1<<27)/125.0e6;
	*(ptrToRadio+RADIO_TUNER_FAKE_ADC_PINC_OFFSET) = (int)pinc;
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

int main()
{

// first, get a pointer to the peripheral base address using /dev/mem and the function mmap
    volatile unsigned int *my_periph = get_a_pointer(RADIO_PERIPH_ADDRESS);
    volatile unsigned int *axi_fifo = get_a_pointer(AXI_FIFO_ADDRESS);
    if (my_periph == NULL || axi_fifo == NULL)
    {
        printf("Failed to initialize peripherals.\n");
        return 1;
    }
    printf("\r\n\r\n\r\nLab 11 David Tso - Milestone 2 Demo\n\r");

    // Initialize radio.
    *(my_periph + RADIO_TUNER_CONTROL_REG_OFFSET) = 0;

    // Configure radio frequencies. Play 10KHz sound.
    radioTuner_setAdcFreq(my_periph, 30e6 + 10000);
    radioTuner_tuneRadio(my_periph, 30e6);

    printf("hello I am going to read 10 seconds worth of data now...\n");
    uint32_t total_words_read_count = 0;
    uint32_t data;

    // Read 480000 words/samples from the FIFO.
    // Should take around 10 seconds.
    while (total_words_read_count < 480000)
    {
        data = read_word_from_fifo(axi_fifo);
        total_words_read_count++;
    }
    printf("Finished!\n");

    // Set ADC frequency to 30MHz. Should not hear any sound.
    radioTuner_setAdcFreq(my_periph, 30e6);

    // Release the peripherals we mapped in beginning.
    munmap((void *)my_periph, 4096);
    munmap((void *)axi_fifo, 4096);

    return 0;
}
