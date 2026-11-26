# RTOS observation helpers; no mailbox commands, forced READY or actuation.
define gateway_status
  p g_shb_rtos
  p g_shb_gateway
end
document gateway_status
Inspect four-task diagnostics and logical channel states. Resume CPU for live inputs.
end
define gateway_inputs
  p g_p3_pot
  p g_p3_adc
end

define gateway_peer_status
  p g_shb_pa3
end
