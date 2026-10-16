/* Stack rules inclusion.*/
INCLUDE ../rules_stacks.ld

/* Code rules inclusion.*/
INCLUDE ../rules_code.ld

/* Data rules inclusion.*/
INCLUDE ../rules_data.ld

/* Memory rules inclusion.*/
INCLUDE ../rules_memory.ld

/* Bootloader version block (BootInfo_t, see board.h): located at a fixed address, 
   FW_BOOT_INFO_ADDR, which corresponds to the last 64 bytes of the 8 KB bootloader region. 
   In the absence of an AT section/region directive, LMA equals VMA, and `objcopy -O binary` 
   pads the gap between the end of the code and this block with zeros. 
   Any overflow or overlap within the 8 KB region is detected by the linker (flash0 = 8k).*/
SECTIONS
{
    .boot_info 0x08001FC0 :
    {
        KEEP(*(.boot_info))
        KEEP(*(.boot_info.*))
    }
}
