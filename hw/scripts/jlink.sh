# Licensed to the Apache Software Foundation (ASF) under one
# or more contributor license agreements.  See the NOTICE file
# distributed with this work for additional information
# regarding copyright ownership.  The ASF licenses this file
# to you under the Apache License, Version 2.0 (the
# "License"); you may not use this file except in compliance
# with the License.  You may obtain a copy of the License at
#
#   http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing,
# software distributed under the License is distributed on an
# "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY
# KIND, either express or implied.  See the License for the
# specific language governing permissions and limitations
# under the License.

. "$CORE_PATH"/hw/scripts/common.sh

JLINK_GDB_SERVER=JLinkGDBServer

jlink_target_cmd () {
    if [ -z $JLINK_REMOTE ]; then
        JLINK_TARGET_CMD="target remote localhost:$PORT"
    else
        JLINK_TARGET_HOST=`echo $JLINK_REMOTE | cut -d : -f 1 -s`
        if [ -z $JLINK_TARGET_HOST ]; then
            JLINK_TARGET_HOST=$JLINK_REMOTE
            JLINK_TARGET_PORT=2331
        else
            JLINK_TARGET_PORT=`echo $JLINK_REMOTE | cut -d : -f 2`
        fi
        JLINK_TARGET_CMD="target remote $JLINK_TARGET_HOST:$JLINK_TARGET_PORT"
    fi
}

jlink_sn () {
    if [ -n "$JLINK_SN" ]; then
        EXTRA_JTAG_CMD="-select usb=$JLINK_SN $EXTRA_JTAG_CMD"
    elif [ -n "$MYNEWT_VAL_MYNEWT_DEBUGGER_SN" ]; then
        EXTRA_JTAG_CMD="-select usb=$MYNEWT_VAL_MYNEWT_DEBUGGER_SN $EXTRA_JTAG_CMD"
    fi
}

#
# Flash programming method used by jlink_load, environment variables
# override syscfg values:
# JLINK_LOAD_METHOD
#   restore - gdb restore command through JLinkGDBServer (default)
#   loadbin - J-Link Commander loadbin + verifybin
# JLINK_PIN_RESET (loadbin only)
#   1 - start target with a pulse on nRESET pin instead of J-Link reset
# JLINK_SPEED (loadbin only)
#   interface speed in kHz (default 4000)
#
JLINK_LOAD_METHOD=${JLINK_LOAD_METHOD:-${MYNEWT_VAL_MYNEWT_DOWNLOADER_JLINK_LOAD_METHOD:-restore}}
JLINK_PIN_RESET=${JLINK_PIN_RESET:-${MYNEWT_VAL_MYNEWT_DOWNLOADER_JLINK_PIN_RESET:-0}}
JLINK_SPEED=${JLINK_SPEED:-4000}

#
# Loads FILE_NAME to FLASH_OFFSET with J-Link Commander loadbin.
# J-Link Commander exits with 0 even if commands fail, success is
# detected from verifybin output.
#
jlink_loadbin () {
    local jlink_exe=JLinkExe
    local cmd_file=.jlink_cmds
    local load_file
    local args
    local sn=${JLINK_SN:-$MYNEWT_VAL_MYNEWT_DEBUGGER_SN}
    local out
    local rc

    if [ $WINDOWS -eq 1 ]; then
        jlink_exe=JLink.exe
    fi

    # J-Link commands do not handle paths with spaces, use a path
    # relative to the current directory if possible.
    load_file=${FILE_NAME#"$(pwd)"/}
    # loadbin needs .bin extension
    case "$load_file" in
        *.bin)
            ;;
        *)
            load_file=$load_file.bin
            cp "$FILE_NAME" "$load_file" || exit 1
            ;;
    esac

    args="-device $JLINK_DEV -if ${JLINK_IF:-SWD} -speed $JLINK_SPEED"
    args="$args -autoconnect 1 -NoGui 1"
    if [ -n "$JLINK_TARGET_HOST" ]; then
        args="$args -IP $JLINK_TARGET_HOST"
    elif [ -n "$sn" ]; then
        args="$args -USB $sn"
    fi

    echo "r" > $cmd_file
    echo "loadbin $load_file $FLASH_OFFSET" >> $cmd_file
    echo "verifybin $load_file $FLASH_OFFSET" >> $cmd_file
    if [ "$JLINK_PIN_RESET" = "1" ]; then
        echo "r0" >> $cmd_file
        echo "sleep 100" >> $cmd_file
        echo "r1" >> $cmd_file
    else
        echo "r" >> $cmd_file
        echo "g" >> $cmd_file
    fi
    echo "qc" >> $cmd_file

    out=`$jlink_exe $args $EXTRA_JTAG_CMD -CommandFile $cmd_file 2>&1`
    rc=$?

    rm -f $cmd_file
    if [ "$load_file" != "${FILE_NAME#"$(pwd)"/}" ]; then
        rm -f "$load_file"
    fi

    echo "$out"

    if [ $rc -ne 0 ] || ! echo "$out" | grep -q "^Verify successful"; then
        echo "J-Link download failed"
        exit 1
    fi

    return 0
}

#
# Loads FILE_NAME to FLASH_OFFSET with gdb restore command through
# JLinkGDBServer.
#
jlink_gdb_restore () {
    GDB_CMD_FILE=.gdb_cmds
    GDB_OUT_FILE=.gdb_out

    gdb_detect
    jlink_sn

    if [ $WINDOWS -eq 1 ]; then
        JLINK_GDB_SERVER=JLinkGDBServerCL
    fi

    # XXX for some reason JLinkExe overwrites flash at offset 0 when
    # downloading somewhere in the flash. So need to figure out how to tell it
    # not to do that, or report failure if gdb fails to write this file
    #
    if [ -z $JLINK_TARGET_HOST ]; then
        echo "shell sh -c \"trap '' 2; $JLINK_GDB_SERVER -device $JLINK_DEV -speed 1000 -if SWD -port $PORT -singlerun $EXTRA_JTAG_CMD  &\" " > $GDB_CMD_FILE
    fi
    echo "$JLINK_TARGET_CMD" >> $GDB_CMD_FILE
    echo "mon reset" >> $GDB_CMD_FILE
    # gdb restore command cannot handle paths with spaces, use a path
    # relative to the current directory if possible.
    echo "restore ${FILE_NAME#"$(pwd)"/} binary $FLASH_OFFSET" >> $GDB_CMD_FILE

    # XXXX 'newt run' was not always updating the flash on nrf52dk. With
    # 'info reg' in place it seems to work every time. Not sure why.
    echo "info reg" >> $GDB_CMD_FILE

    # Reset the device a second time.  Some devices seem to be stuck in a weird
    # state when they are programmed (e.g., looping in a default interrupt
    # handler).  The reset clears the bad state.
    echo "mon reset" >> $GDB_CMD_FILE

    echo "quit" >> $GDB_CMD_FILE

    msgs=`$GDB -x $GDB_CMD_FILE 2>&1`
    echo "$msgs" > $GDB_OUT_FILE

    rm $GDB_CMD_FILE

    # Echo output from script run, so newt can show it if things go wrong.
    # JLinkGDBServer always exits with non-zero error code, regardless of
    # whether there was an error during execution of it or not. So we cannot
    # use it.
    echo "$msgs"

    error=`echo $msgs | grep error`
    if [ -n "$error" ]; then
        exit 1
    fi

    error=`echo $msgs | grep -i failed`
    if [ -n "$error" ]; then
        exit 1
    fi

    error=`echo $msgs | grep -i "unknown / supported"`
    if [ -n "$error" ]; then
        exit 1
    fi

    error=`echo $msgs | grep -i "not found"`
    if [ -n "$error" ]; then
        exit 1
    fi

    return 0
}

#
# FILE_NAME is the file to load
# FLASH_OFFSET is location in the flash
# JLINK_DEV is what we tell JLinkGDBServer this device to be
#
jlink_load () {
    windows_detect
    parse_extra_jtag_cmd $EXTRA_JTAG_CMD
    jlink_target_cmd

    if [ -z "$FILE_NAME" ]; then
        echo "Missing filename"
        exit 1
    fi
    if [ ! -f "$FILE_NAME" ]; then
        # tries stripping current path for readability
        FILE=${FILE_NAME##$(pwd)/}
        echo "Cannot find file" "$FILE"
        exit 1
    fi
    if [ -z $FLASH_OFFSET ]; then
        echo "Missing flash offset"
        exit 1
    fi

    echo "Downloading" "$FILE_NAME" "to" $FLASH_OFFSET

    case "$JLINK_LOAD_METHOD" in
        restore)
            jlink_gdb_restore
            ;;
        loadbin)
            jlink_loadbin
            ;;
        *)
            echo "Unknown JLINK_LOAD_METHOD $JLINK_LOAD_METHOD (restore or loadbin)"
            exit 1
            ;;
    esac
}

#
# FILE_NAME is the file to debug
# NO_GDB is set if we should not start gdb
# JLINK_DEV is what we tell JLinkGDBServer this device to be
# EXTRA_GDB_CMDS is for extra commands to pass to gdb
# RESET is set if we should reset the target at attach time
#
jlink_debug() {
    windows_detect
    gdb_detect
    if [ $WINDOWS -eq 1 ]; then
        JLINK_GDB_SERVER=JLinkGDBServerCL
    fi
    parse_extra_jtag_cmd $EXTRA_JTAG_CMD
    jlink_target_cmd
    jlink_sn

    if [ -z "$NO_GDB" ]; then
        GDB_CMD_FILE=.gdb_cmds

        if [ -z "$FILE_NAME" ]; then
            echo "Missing filename"
            exit 1
        fi
        if [ ! -f "$FILE_NAME" ]; then
            echo "Cannot find file" "$FILE_NAME"
            exit 1
        fi

        echo "Debugging" "$FILE_NAME"

        if [ -z $JLINK_TARGET_HOST ]; then
            #
            # Block Ctrl-C from getting passed to jlink server.
            #
            set -m
            $JLINK_GDB_SERVER -device $JLINK_DEV -speed 4000 -if SWD -port $PORT -singlerun $EXTRA_JTAG_CMD  > /dev/null &
            set +m
        fi

        echo "$JLINK_TARGET_CMD" > $GDB_CMD_FILE
        # Whether target should be reset or not
        if [ ! -z "$RESET" ]; then
            echo "mon reset" >> $GDB_CMD_FILE
            echo "si" >> $GDB_CMD_FILE
        fi
        echo "$EXTRA_GDB_CMDS" >> $GDB_CMD_FILE

        $GDB -x $GDB_CMD_FILE "$FILE_NAME"
    else
        $JLINK_GDB_SERVER -device $JLINK_DEV -speed 4000 -if SWD -port $PORT -singlerun $EXTRA_JTAG_CMD
    fi
    return 0
}
