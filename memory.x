MEMORY
{
  /* App region: 0x00000 - 0x70000 (448K).
   * Storage starts at 0x70000 and uses 16 x 4K sectors = 64K, ending at 0x80000.
   * Do not grow the app past 448K without moving or shrinking storage. */
  FLASH : ORIGIN = 0x00000000, LENGTH = 448K
  RAM : ORIGIN = 0x20000000, LENGTH = 64K
}
