/* Native execution safepoint at the synchronous CDVD hardware-wrapper seam.
 * Retail can receive timer interrupts while this loop executes; native C has no
 * MMIO/kernel call here otherwise. Advance only the kernel/device clock: its
 * real alarm handlers and ready EE threads perform CRI service, not this wait.
 */
extern void p4pc_poll_devices(void);
#ifdef __3DS__
extern void p4pc_wait_frame_boundary(void);
extern int p4pc_adxf_background_pending(void);
#endif

void H_Cdvd_ReadSync(HCdvd *cdvd)
{
    while (true) {
        if (!H_Cdvd_IsFileLoaded(cdvd)) {
            H_Cdvd_UpdateRequests();
            p4pc_poll_devices();
#ifdef __3DS__
            /* A synchronous caller still waits for the asset, but the
             * guest clock and sound tasks can advance while the SD is busy. */
            if (!H_Cdvd_IsFileLoaded(cdvd) && p4pc_adxf_background_pending())
                p4pc_wait_frame_boundary();
#endif
        } else {
            break;
        }
    }
}
