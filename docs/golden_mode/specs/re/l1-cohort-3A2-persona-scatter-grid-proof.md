# Persona scatter-grid source proof

`005eb590` /64B is PROVEN for the complete25-pair50B Steam coordinate bank at `90c800`, independently identical to NSO63114d. Direct Steam state producer `189819..18989d` and NSO helper `101140` set kind3 and per-cell random timers on the actual13-wide secondary grid of24-byte cells. This newly proves the operation omitted from the existing Persona native-mode proof; ownership alone was not sufficient.

Bind the actual ordered25 RNG draws and new f32 timer equation: low31-bit mask, convert to f32, multiply2^-31 then25, truncate, add15, convert/storef32. Do not use old integer modulo25 or force the result to15..39: f32 rounding near maximum RNG may produce40. Retire old linear indices/old grid dimensions and14 allocation-tail bytes. Preserve the real live-grid state/input/resource/draw owner and native half-live-step. No runtime acceptance, PS2 fallback, fake grid or NSO dependency.
