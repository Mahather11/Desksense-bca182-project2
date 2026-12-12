Import("env")

env.Append(
    ASFLAGS=[
        "-mfpu=fpv4-sp-d16",
        "-mfloat-abi=hard",
    ],
    LINKFLAGS=[
        "-mfpu=fpv4-sp-d16",
        "-mfloat-abi=hard",
    ],
)
