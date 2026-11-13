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

# Explicit driver-0 illumination; no broadcast, readdressing or NVM writes.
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
    echo Usage: p3_level0 LEVEL (integer 1..200, DALI code, not percent).\n
  else
    if $arg0 < 1 || $arg0 > 200 || $arg0 != (unsigned int)$arg0
      echo Level rejected; allowed integers: 1..200. No request written.\n
    else
      if g_p3_light.version == 1
        echo Driver 0: two-second level test followed by OFF. Do not halt CPU.\n
        set $p3_light_command = (0xc0de0007 | ((unsigned int)$arg0 << 8))
        p3_request $p3_light_command
      else
        echo Illumination extension absent. Rebuild/load P3_Debug.\n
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
  print g_p3_local
  print g_p3_driver
end

define local_stop
  if g_p3_local.version != 1 || g_p3.clock_hz != 8000000 || g_p3.state != 2
    echo Local application is not ready; no request written.\n
  else
    if g_p3_local.phase == 4
      echo Local application is already stopped.\n
    else
      thbreak p3_operation_finished
      set variable g_p3_local.stop = 1
      continue
    end
  end
end

define local_history
  print g_p3_local.history
end
