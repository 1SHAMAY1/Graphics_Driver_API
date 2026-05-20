// =============================================================================
// Project:     Graphics Driver API
// File:        driver_core.h
// Description: Bare-metal headers for the Unified Memory GPU driver.
//              Defines command buffer queues, ray tracing dispatches, and
//              memory mapping protocols (similar to Metal/Vulkan API layer).
// =============================================================================

#ifndef DRIVER_CORE_H
#define DRIVER_CORE_H

#include <stdint.h>
#include <stdbool.h>

// ---------------------------------------------------------
// Memory Map & Hardware Registers (Base Addresses)
// ---------------------------------------------------------
#define GPU_MMIO_BASE         0x80000000
#define GPU_REG_DOORBELL      (GPU_MMIO_BASE + 0x00)
#define GPU_REG_STATUS        (GPU_MMIO_BASE + 0x04)
#define GPU_REG_CMD_RING_ADDR (GPU_MMIO_BASE + 0x08)
#define GPU_REG_CMD_RING_HEAD (GPU_MMIO_BASE + 0x0C)
#define GPU_REG_CMD_RING_TAIL (GPU_MMIO_BASE + 0x10)

// ---------------------------------------------------------
// Command Buffer Structures
// ---------------------------------------------------------
typedef enum {
    CMD_NOP             = 0x00,
    CMD_MEM_COPY        = 0x01,
    CMD_DISPATCH_RT     = 0x02, // Dispatch Ray Tracing Kernel
    CMD_WAIT_IDLE       = 0x03,
    CMD_FLUSH_CACHE     = 0x04
} gpu_opcode_t;

typedef struct {
    gpu_opcode_t opcode;
    uint32_t     flags;
    uint64_t     arg0; // E.g., Source Address / BVH Address
    uint64_t     arg1; // E.g., Dest Address / Ray Buffer Address
    uint32_t     arg2; // E.g., Ray Count
    uint32_t     arg3; // Reserved
} __attribute__((aligned(32))) gpu_cmd_t;

#define RING_BUFFER_SIZE 256

typedef struct {
    gpu_cmd_t commands[RING_BUFFER_SIZE];
    volatile uint32_t head;
    volatile uint32_t tail;
} gpu_cmd_ring_t;

// ---------------------------------------------------------
// API Prototypes
// ---------------------------------------------------------
void gpu_init(void);
void gpu_wait_idle(void);
bool gpu_push_command(gpu_cmd_t cmd);
void gpu_ring_doorbell(void);
void gpu_dispatch_raytracing(uint64_t bvh_addr, uint64_t ray_buffer_addr, uint32_t ray_count);

#endif // DRIVER_CORE_H
