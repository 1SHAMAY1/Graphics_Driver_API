// =============================================================================
// Project:     Graphics Driver API
// File:        driver_core.c
// Description: Implementation of the bare-metal GPU driver API.
//              Handles ringing the doorbell to wake the GPU over the NoC.
// =============================================================================

#include "driver_core.h"

// Simulated Unified Memory Pointer for the Ring Buffer
static gpu_cmd_ring_t* gpu_ring = (gpu_cmd_ring_t*)0x40000000; // Mapped in unified memory

// ---------------------------------------------------------
// API Implementations
// ---------------------------------------------------------
void gpu_init(void) {
    // Reset ring buffer
    gpu_ring->head = 0;
    gpu_ring->tail = 0;

    // Tell GPU hardware where the ring buffer is located in UMA
    volatile uint32_t* hw_ring_addr = (uint32_t*)GPU_REG_CMD_RING_ADDR;
    *hw_ring_addr = (uint32_t)(uintptr_t)gpu_ring;
}

void gpu_wait_idle(void) {
    volatile uint32_t* hw_status = (uint32_t*)GPU_REG_STATUS;
    // Poll until GPU is idle (Bit 0 == 1 means idle)
    while ((*hw_status & 0x01) == 0) {
        // Yield or WFI (Wait for Interrupt)
    }
}

bool gpu_push_command(gpu_cmd_t cmd) {
    uint32_t next_tail = (gpu_ring->tail + 1) % RING_BUFFER_SIZE;
    
    // Check if ring is full
    if (next_tail == gpu_ring->head) {
        return false; // Queue full
    }

    // Write command
    gpu_ring->commands[gpu_ring->tail] = cmd;
    
    // Advance tail
    gpu_ring->tail = next_tail;
    return true;
}

void gpu_ring_doorbell(void) {
    // Update GPU hardware tail pointer over MMIO
    volatile uint32_t* hw_tail = (uint32_t*)GPU_REG_CMD_RING_TAIL;
    *hw_tail = gpu_ring->tail;

    // Ring doorbell register to wake up the GPU Command Processor
    volatile uint32_t* hw_doorbell = (uint32_t*)GPU_REG_DOORBELL;
    *hw_doorbell = 1;
}

void gpu_dispatch_raytracing(uint64_t bvh_addr, uint64_t ray_buffer_addr, uint32_t ray_count) {
    gpu_cmd_t cmd;
    cmd.opcode = CMD_DISPATCH_RT;
    cmd.flags  = 0;
    cmd.arg0   = bvh_addr;
    cmd.arg1   = ray_buffer_addr;
    cmd.arg2   = ray_count;
    cmd.arg3   = 0;

    // Wait if queue is full
    while (!gpu_push_command(cmd)) {
        // Wait for GPU to process
    }

    gpu_ring_doorbell();
}
