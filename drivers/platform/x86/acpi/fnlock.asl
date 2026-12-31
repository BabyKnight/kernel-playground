DefinitionBlock ("", "SSDT", 2, "VINCNT", "FNLOCK01", 0x00000003)
{
    Scope (\_SB)
    {
        Device (FNK0)
        {
            Name (_HID, "VFNK0001")
            Name (_UID, Zero)
            Name (_STA, 0x0F)

			// FnLock status: 0 = Disabled, 1 = Enabled
			Name (FSTA, Zero)
			
			// Get FnLock status
			Method (GFNK, 0, Serialized)
			{
				Return (FSTA)
			}

			// Set FnLock status
			Method (SFNK, 1, Serialized)
			{
				If (LGreater (Arg0, One))
				{
					Return (One)
				}

				Store (Arg0, FSTA)

				Return (Zero)
			}
        }
    }
}
