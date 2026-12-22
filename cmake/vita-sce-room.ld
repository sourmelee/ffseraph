/* vita-elf-create appends the module's import and export tables after the
   code segment. The default script can start the data segment a few bytes
   after the code, so the tables then overlap it. Ending the code on a page
   boundary (plus the 4-byte .eh_frame terminator) always leaves 4 KiB. */
SECTIONS
{
  .vita_sce_room (READONLY) : { BYTE(0); . = ALIGN(0x1000); }
}
INSERT AFTER .ARM.exidx;
