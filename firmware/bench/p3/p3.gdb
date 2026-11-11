# Source after loading symbols. Pause only while P3 is idle, then invoke a command.
# Each command resumes and stops automatically at its terminal hook.
# Inspect g_p3 in ordinary Expressions while stopped.
define p3_status
  print g_p3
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
