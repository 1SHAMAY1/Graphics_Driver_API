// =============================================================================
// Project:     Graphics Driver API
// File:        test_driver.c
// Description: User-space mock unit test for the bare-metal ring buffer and 
//              doorbell MMIO driver.
// =============================================================================

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "../include/driver_core.h"

// Mock the unified memory heap for testing
#define MOCK_HEAP_SIZE (1024 * 1024)
static uint8_t mock_heap[MOCK_HEAP_SIZE];
static uint32_t heap_offset = 0;

// Override the UMA allocator for testing
void* uma_alloc(size_t size) {
    if (heap_offset + size > MOCK_HEAP_SIZE) return NULL;
    void* ptr = &mock_heap[heap_offset];
    heap_offset += size;
    return ptr;
}

int main() {
    printf("Starting Graphics Driver API Test...\n");

    // 1. Initialize the Ring Buffer
    gpu_ring_buffer_t* ring = gpu_ring_init(64); // 64 commands
    if (!ring) {
        printf("Failed to initialize ring buffer.\n");
        return -1;
    }
    printf("Ring buffer initialized at %p with capacity %u\n", ring->buffer, ring->capacity);

    // 2. Submit a mock Draw Triangle command
    gpu_command_t cmd1;
    cmd1.opcode = GPU_CMD_DRAW_TRI;
    cmd1.payload[0] = 0x00000000; // Vertex 0 pointer
    cmd1.payload[1] = 0x00000100; // Vertex 1 pointer
    cmd1.payload[2] = 0x00000200; // Vertex 2 pointer
    
    printf("Pushing Draw Triangle command to ring buffer...\n");
    gpu_ring_push(ring, &cmd1);

    // 3. Submit a mock Ray Tracing Dispatch command
    gpu_command_t cmd2;
    cmd2.opcode = GPU_CMD_DISPATCH_RT;
    cmd2.payload[0] = 32; // Warps
    
    printf("Pushing Ray Tracing Dispatch command to ring buffer...\n");
    gpu_ring_push(ring, &cmd2);

    // 4. Verify Doorbell and Tail Index
    printf("Tail Index is now: %u\n", ring->tail);
    assert(ring->tail == 2);
    
    // Simulate the hardware reading the doorbell register
    printf("Hardware Doorbell Register value: %u\n", *(ring->doorbell_reg));
    assert(*(ring->doorbell_reg) == 2);

    printf("Test Passed: Ring buffer mechanics and MMIO doorbell function correctly!\n");

    return 0;
}
