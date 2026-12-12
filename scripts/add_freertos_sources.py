# Project-owned resolver for the FreeRTOS sources bundled with the pinned
# STM32CubeF4 PlatformIO framework. No user-specific installation path is used.
Import("env")

import os

framework_dir = env.PioPlatform().get_package_dir("framework-stm32cubef4")
if not framework_dir:
    raise RuntimeError("PlatformIO could not resolve framework-stm32cubef4")

source_root = os.path.join(
    framework_dir, "Middlewares", "Third_Party", "FreeRTOS", "Source"
)
kernel_header = os.path.join(source_root, "tasks.c")
with open(kernel_header, "r", encoding="utf-8", errors="replace") as handle:
    if "FreeRTOS Kernel V10.3.1" not in handle.read(1024):
        raise RuntimeError("Expected bundled FreeRTOS Kernel V10.3.1")

port_dir = os.path.join(source_root, "portable", "GCC", "ARM_CM4F")
source_files = [
    "tasks.c",
    "queue.c",
    "list.c",
    "portable/GCC/ARM_CM4F/port.c",
    "portable/MemMang/heap_4.c",
]
for relative in source_files:
    if not os.path.isfile(os.path.join(source_root, relative.replace("/", os.sep))):
        raise RuntimeError("Required FreeRTOS source is missing: " + relative)

env.Append(CPPPATH=[
    os.path.join(source_root, "include"),
    port_dir,
])

source_filter = " ".join(["-<*>"] + ["+<" + name + ">" for name in source_files])
env.BuildSources(
    os.path.join("$BUILD_DIR", "FreeRTOSKernel"),
    source_root,
    source_filter,
)
print("FreeRTOS: Kernel 10.3.1, GCC ARM_CM4F, heap_4; selected 5 source files")
