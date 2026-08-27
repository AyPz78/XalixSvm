#pragma once

namespace SVM
{

    //0x10 bytes (sizeof)

#pragma pack(push, 1)
    typedef struct _KDESCRIPTOR
    {
        USHORT Limit;                                                           //0x6
        PVOID Base;                                                             //0x8
    } KDESCRIPTOR, * PKDESCRIPTOR;
#pragma pack(pop)



}