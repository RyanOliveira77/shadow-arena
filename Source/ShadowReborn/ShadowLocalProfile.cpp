#include "ShadowLocalProfile.h"

bool UShadowLocalProfile::IsValidDisplayName(const FString& Name)
{
    if (Name.Len()<3 || Name.Len()>20) return false;
    for (TCHAR C : Name)
        if (!((C>='A' && C<='Z') || (C>='a' && C<='z') || (C>='0' && C<='9') || C=='_' || C=='-')) return false;
    return true;
}
