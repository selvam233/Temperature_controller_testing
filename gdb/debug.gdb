# Used by `make debug`:  gdb -q -x gdb/debug.gdb build/debug/temp_controller.exe
set pagination off
set print pretty on

# Trace every control cycle without stopping
break temp_controller_update
commands
  silent
  printf "update(): fan=%d safe=%d\n", ctrl->fan_state, ctrl->in_safe_state
  continue
end

# Stop (and show the call stack) whenever the safe state is entered
break enter_safe_state
commands
  printf "SAFE STATE entered, cause=%d (1=NULL 2=PARAM 3=SENSOR 4=RANGE 5=ACTUATOR)\n", cause
  bt
  print *ctrl
end

run
# At the (gdb) prompt: next / step / finish / continue / print temp_c / quit
