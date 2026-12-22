# NoKernel
This is a passion project.
# EFI
Using x64 [prebuilt OVMFs](https://github.com/rust-osdev/ovmf-prebuilt) from Tianocore's [EDK2](https://github.com/tianocore/edk2)

# Bootloader
References:
- [systemd-boot](https://github.com/ivandavidov/systemd-boot/blob/master/project/src/sd-boot)

# Kernel
Current Features and TODO:
- [x] Framebuffer
- [x] Memory Allocation
- [x] X86_64 Interrupts
- [x] System Timer
  - [X] Event Scheduler
    - [ ] Implement buffer index recycling
- [ ] Drivers
  - [x] AHCI/PCI
  - [x] GPT Support
  - [ ] FAT32
    - [x] Reading
    - [ ] Writing
  - [x] Keyboard
    - [ ] Write documentation for the .nkloc format
- [ ] ELF
  - [ ] Parsing
  - [ ] Processes
- [ ] initramfs
