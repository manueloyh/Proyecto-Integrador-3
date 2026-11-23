# Source after loading symbols. Pause only while P3 is idle, then invoke a command.
# Each command resumes and stops automatically at its terminal hook.
# Inspect g_p3 in ordinary Expressions while stopped.
define p3_status
  print g_p3
end

define p3_light_status
  print g_p3_light
end

define p3_request
  if g_p3.magic != 0x50334431 || g_p3.version != 1
    echo P3 firmware signature absent. No request written.\n
  else
    if g_p3.clock_hz != 8000000
      echo P3 clock is not ready. No request written.\n
    else
    if g_p3.state != 1 && g_p3.state != 3 && g_p3.state != 4
      echo P3 is not idle. No request written.\n
    else
      if g_p3.command != 0
        echo A command is already pending. No request written.\n
      else
        thbreak p3_operation_finished
        set variable g_p3.command = $arg0
        continue
      end
    end
    end
  end
end

define p3_scan
  p3_request 0xc0de0001
end

define p3_assign0
  echo Requires ONE physical DALI gear on the bus; programming short address 0.\n
  p3_request 0xc0de0002
end

define p3_assign1
  echo Requires ONE physical DALI gear on the bus; programming short address 1.\n
  p3_request 0xc0de0003
end

define p3_verify0
  p3_request 0xc0de0004
end

define p3_verify1
  p3_request 0xc0de0005
end

# Addressed illumination for drivers 0 and 1.
# Must run without manual halt: cleanup is software, not a safety interlock.
define p3_off0
  if g_p3_light.version == 1
    p3_request 0xc0de0006
  else
    echo Illumination extension absent. Rebuild/load P3_Debug.\n
  end
end

define p3_on0
  p3_level0 160
end

define p3_level0
  if $argc != 1
    echo Usage: p3_level0 LEVEL (integer 1..200, DALI code).\n
  else
    p3_light_pulse 0 7 $arg0
  end
end

define p3_off1
  p3_request 0xc0de000c
end

define p3_on1
  p3_level1 160
end

define p3_level1
  if $argc != 1
    echo Usage: p3_level1 LEVEL (integer 1..200, DALI code).\n
  else
    p3_light_pulse 1 13 $arg0
  end
end

define p3_max0
  echo Pulsing driver 0 at its configured MAX LEVEL for two seconds, then OFF. Do not halt CPU.\n
  p3_request 0xc0de000e
end

define p3_max1
  echo Pulsing driver 1 at its configured MAX LEVEL for two seconds, then OFF. Do not halt CPU.\n
  p3_request 0xc0de000f
end

define p3_light_pulse
  if $argc != 3
    echo Use p3_level0 LEVEL or p3_level1 LEVEL.\n
  else
    if ($arg0 != 0 || $arg1 != 7) && ($arg0 != 1 || $arg1 != 13)
      echo Unsupported driver or operation. No request written.\n
    else
      if $arg2 < 1 || $arg2 > 200 || $arg2 != (unsigned int)$arg2
        echo Level rejected; allowed integers: 1..200. No request written.\n
      else
        if g_p3_light.version == 1
          printf "Driver %u: two-second level test followed by OFF. Do not halt CPU.\n", (unsigned int)$arg0
          set $p3_light_command = (0xc0de0000 | $arg1 | ((unsigned int)$arg2 << 8))
          p3_request $p3_light_command
        else
          echo Illumination extension absent. Rebuild/load P3_Debug.\n
        end
      end
    end
  end
end

# Requires updated firmware; earlier images reject operation 8 as BAD_COMMAND.
define p3_probe
  echo Read-only broadcast presence query. ONE physical gear must be connected.\n
  p3_request 0xc0de0008
end

define p3_diagnose0
  echo Read-only status, fade, limits and actual level of gear 0.\n
  p3_request 0xc0de0009
end

define p3_driver_status
  print g_p3_driver
end

define local_status
  echo J1 / driver 0 (A)\n
  print g_p3_local[0]
  echo J2 / driver 1 (B)\n
  print g_p3_local[1]
end

define local_stop
  if g_p3_local[0].version != 1 || g_p3_local[1].version != 1 || g_p3.clock_hz != 8000000 || g_p3.state != 2
    echo Local application is not ready.\n
  else
    if g_p3_local[0].phase == 4 && g_p3_local[1].phase == 4
      echo Both channels are already stopped.\n
    else
      thbreak p3_operation_finished
      set variable g_p3_local[0].stop = 1
      set variable g_p3_local[1].stop = 1
      continue
    end
  end
end

define local_history
  echo J1 / driver 0 (A)\n
  print g_p3_local[0].history
  echo J2 / driver 1 (B)\n
  print g_p3_local[1].history
end

# Simulated conversions for the J3/PA4 potentiometer input.
define local_pot_status
  print g_p3_pot
  print g_p3_adc
end

define local_pot_adc
  if $argc != 1
    echo Usage: local_pot_adc ADC (integer 0..4095).\n
  else
    if $arg0 < 0 || $arg0 > 4095 || $arg0 != (unsigned int)$arg0
      echo ADC rejected; allowed integers 0..4095.\n
    else
      if g_p3_pot.version == 1 && g_p3.state == 2
        set variable g_p3_pot.simulated_adc = (unsigned int)$arg0
        set variable g_p3_pot.simulation_enabled = 1
        echo Simulated ADC selected. Resume the CPU to process samples.\n
      else
        echo Load and initialize Local_Debug before injecting ADC readings.\n
      end
    end
  end
end

# Return to physical J3; four new real conversions refill the filter.
define local_pot_real
  if g_p3_pot.version == 1 && g_p3.state == 2
    set variable g_p3_pot.simulation_enabled = 0
    echo Physical J3 ADC selected. Resume the CPU.\n
  else
    echo Load and initialize Local_Debug first.\n
  end
end
