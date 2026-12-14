ASSERT(_iram_end <= 0x403b0000, "IRAM overlaps radio banks")
ASSERT(_data_end <= 0x3fcc0000, "data overlaps radio banks")
ASSERT(_bss_end <= 0x3fcc0000, "BSS overlaps radio banks")
