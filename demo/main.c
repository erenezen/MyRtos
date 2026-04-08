/* Test application for MyRTOS. */

#include "myrtos.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BUFFER_SIZE 8

static int       g_sensor_buffer[BUFFER_SIZE];
static int       g_buffer_head = 0;
static int       g_buffer_count = 0;
static mutex_t   g_buffer_mutex;
static semaphore_t g_data_ready;
static semaphore_t g_space_avail;

static volatile int g_total_produced = 0;
static volatile int g_total_consumed = 0;
static volatile int g_led_state      = 0;

static void sensor_task(void *arg)
{
    (void)arg;
    int reading = 100;

    for (int i = 0; i < 20; i++) {
        reading = 100 + (i * 7) % 50;

        sem_wait(&g_space_avail);

        mutex_lock(&g_buffer_mutex);
        {
            int idx = (g_buffer_head + g_buffer_count) % BUFFER_SIZE;
            g_sensor_buffer[idx] = reading;
            g_buffer_count++;
            g_total_produced++;

            rtos_log("SENSOR: Wrote reading=%d (buffer %d/%d)\n",
                     reading, g_buffer_count, BUFFER_SIZE);
        }
        mutex_unlock(&g_buffer_mutex);

        sem_post(&g_data_ready);

        task_sleep(150);
    }

    rtos_log("SENSOR: Task complete. Total readings: %d\n",
             g_total_produced);
}

static void processor_task(void *arg)
{
    (void)arg;
    int processed;

    for (int i = 0; i < 20; i++) {
        sem_wait(&g_data_ready);

        mutex_lock(&g_buffer_mutex);
        {
            int val = g_sensor_buffer[g_buffer_head];
            g_buffer_head = (g_buffer_head + 1) % BUFFER_SIZE;
            g_buffer_count--;
            g_total_consumed++;

            processed = val * 2 + 10;

            rtos_log("PROC:   Read=%d -> Processed=%d (buffer %d/%d)\n",
                     val, processed, g_buffer_count, BUFFER_SIZE);
        }
        mutex_unlock(&g_buffer_mutex);

        sem_post(&g_space_avail);

        task_sleep(100);
    }

    rtos_log("PROC:   Task complete. Total processed: %d\n",
             g_total_consumed);
}

static void logger_task(void *arg)
{
    (void)arg;

    for (int i = 0; i < 10; i++) {
        mutex_lock(&g_buffer_mutex);
        {
            rtos_log("LOG:    === System Status ===\n");
            rtos_log("LOG:    Buffer: %d/%d items | "
                     "Produced: %d | Consumed: %d | LED: %s\n",
                     g_buffer_count, BUFFER_SIZE,
                     g_total_produced, g_total_consumed,
                     g_led_state ? "ON" : "OFF");
        }
        mutex_unlock(&g_buffer_mutex);

        task_sleep(300);
    }

    rtos_log("LOG:    Logger task complete.\n");
}

static void led_task(void *arg)
{
    (void)arg;

    for (int i = 0; i < 15; i++) {
        g_led_state = !g_led_state;
        rtos_log("LED:    %s  %s\n",
                 g_led_state ? "[*]" : "[ ]",
                 g_led_state ? "ON" : "OFF");

        task_sleep(200);
    }

    rtos_log("LED:    Heartbeat task complete.\n");
}

int main(void)
{
    myrtos_init();

    mutex_init(&g_buffer_mutex);
    sem_init_rtos(&g_data_ready,  0);
    sem_init_rtos(&g_space_avail, BUFFER_SIZE);

    task_create("Sensor",    sensor_task,    NULL, 10, 0);
    task_create("Processor", processor_task, NULL,  5, 0);
    task_create("Logger",    logger_task,    NULL,  3, 0);
    task_create("LED-Blink", led_task,       NULL,  1, 0);

    myrtos_start(10);

    printf("\n[RTOS] Demo Complete.\n");

    return 0;
}
