DefinitionBlock ("", "SSDT", 2, "VINCNT", "FNLOCK01", 0x00000001)
{
    Scope (\_SB)
    {
        Device (FNK0)
        {
            Name (_HID, "VFNK0001")
            Name (_UID, Zero)
            Name (_STA, 0x0F)
        }
    }
}
