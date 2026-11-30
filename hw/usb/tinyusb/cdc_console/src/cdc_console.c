/*
 * Licensed to the Apache Software Foundation (ASF) under one
 * or more contributor license agreements.  See the NOTICE file
 * distributed with this work for additional information
 * regarding copyright ownership.  The ASF licenses this file
 * to you under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance
 * with the License.  You may obtain a copy of the License at
 *
 *  http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing,
 * software distributed under the License is distributed on an
 * "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY
 * KIND, either express or implied.  See the License for the
 * specific language governing permissions and limitations
 * under the License.
 */

#include <os/mynewt.h>

#include <class/cdc/cdc_device.h>
#include <cdc/cdc.h>

#include <console/console.h>
#include <bsp/bsp.h>

static struct os_event rx_receive_event;
static struct os_event tx_flush_event;
static bool connected;

static const struct cdc_callbacks console_cdc_callback;

cdc_itf_t console_cdc_itf = {
    .callbacks = &console_cdc_callback
};

static void
cdc_schedule_tx_flush(void)
{
    os_eventq_put(os_eventq_dflt_get(), &tx_flush_event);
}

/* Longest wait for space in TX FIFO before characters are dropped */
#define CDC_WRITE_TIMEOUT_MS 100

/* Set when host did not take data in time, cleared on next sent data */
static bool tx_stalled;

static void
cdc_write(int c)
{
    os_time_t time_limit = 0;

    while (tud_cdc_n_write_char(console_cdc_itf.cdc_num, c) == 0) {
        /* FIFO full, start transfer if not started yet */
        tud_cdc_n_write_flush(console_cdc_itf.cdc_num);
        /*
         * Wait for space only in task context, character is dropped
         * when called from interrupt or critical section or when host
         * does not read.
         */
        if (!connected || tx_stalled || !os_started() || os_arch_in_isr() ||
            os_arch_in_critical()) {
            return;
        }
        if (time_limit == 0) {
            time_limit = os_time_get() + os_time_ms_to_ticks32(CDC_WRITE_TIMEOUT_MS);
        } else if (OS_TIME_TICK_GT(os_time_get(), time_limit)) {
            tx_stalled = true;
            return;
        }
        os_time_delay(1);
    }
    if (tud_cdc_n_write_available(console_cdc_itf.cdc_num) == 0) {
        tud_cdc_n_write_flush(console_cdc_itf.cdc_num);
    }
}

int
console_out_nolock(int c)
{
    if ('\n' == c) {
        cdc_write('\r');
    }
    cdc_write(c);

    cdc_schedule_tx_flush();

    return c;
}

void
console_rx_restart(void)
{
    os_eventq_put(os_eventq_dflt_get(), &rx_receive_event);
}

static void
tx_flush_ev_cb(struct os_event *ev)
{
    /*
     * Start transfer of whatever is in TX FIFO. If previous transfer is
     * still in progress, TinyUSB sends remaining data when it completes.
     */
    if (connected) {
        tud_cdc_n_write_flush(console_cdc_itf.cdc_num);
    }
}

static void
cdc_console_tx_complete_cb(cdc_itf_t *itf)
{
    tx_stalled = false;
}

static void
rx_ev_cb(struct os_event *ev)
{
    static int console_rejected_char = -1;
    int ret;

    /* We may have unhandled character - try it first */
    if (console_rejected_char >= 0) {
        ret = console_handle_char(console_rejected_char);
        if (ret < 0) {
            return;
        }
    }

    while (tud_cdc_n_available(console_cdc_itf.cdc_num)) {
        console_rejected_char = tud_cdc_n_read_char(console_cdc_itf.cdc_num);
        if (console_rejected_char >= 0) {
            ret = console_handle_char(console_rejected_char);
            if (ret < 0) {
                return;
            }
        } else {
            break;
        }
    }

    console_rejected_char = -1;
}

static void
cdc_console_line_state_cb(cdc_itf_t *itf, bool dtr, bool rts)
{
    (void)itf;
    (void)rts;

    if (dtr != connected) {
        connected = dtr;
        tx_stalled = false;
        cdc_schedule_tx_flush();
    }
}

/* Invoked when CDC interface received data from host */
static void
cdc_console_rx_cb(cdc_itf_t *itf)
{
    (void)itf;
    os_eventq_put(os_eventq_dflt_get(), &rx_receive_event);
}

static void
cdc_console_line_coding_cb(cdc_itf_t *itf, const cdc_line_coding_t *p_line_coding)
{
    (void)itf;
}

static void
cdc_console_rx_wanted_cb(cdc_itf_t *itf, char wanted_char)
{
    (void)itf;
}

int
usb_cdc_console_pkg_init(void)
{
    rx_receive_event.ev_cb = rx_ev_cb;
    tx_flush_event.ev_cb = tx_flush_ev_cb;

    cdc_itf_add(&console_cdc_itf);

    return 0;
}

int
usb_cdc_console_is_init(void)
{
    return (int)tud_cdc_n_connected(console_cdc_itf.cdc_num);
}

static const struct cdc_callbacks console_cdc_callback = {
    .cdc_rx_cb = cdc_console_rx_cb,
    .cdc_line_coding_cb = cdc_console_line_coding_cb,
    .cdc_line_state_cb = cdc_console_line_state_cb,
    .cdc_rx_wanted_cb = cdc_console_rx_wanted_cb,
    .cdc_send_break_cb = NULL,
    .cdc_tx_complete_cb = cdc_console_tx_complete_cb,
};

