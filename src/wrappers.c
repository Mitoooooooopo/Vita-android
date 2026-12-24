#include <stdio.h>

#include "func_resolver.h"
#define MAKE_WRAPPER(N) \
    uint32_t wrapper_##N(uint32_t r0, uint32_t r1, uint32_t r2, uint32_t r3, \
                          uint32_t sp0, uint32_t sp1, uint32_t sp2) { \
        HleArgs args = {r0, r1, r2, r3, sp0, sp1, sp2}; \
        printf("[HLE] calling %s (NID 0x%08X): r0=0x%08X r1=0x%08X r2=0x%08X r3=0x%08X\n", \
               g_resolved[N].name, g_resolved[N].nid, r0, r1, r2, r3); \
        return g_resolved[N].handler(&args); \
    }
        
MAKE_WRAPPER(0)  MAKE_WRAPPER(1)  MAKE_WRAPPER(2)  MAKE_WRAPPER(3)  MAKE_WRAPPER(4)
MAKE_WRAPPER(5)  MAKE_WRAPPER(6)  MAKE_WRAPPER(7)  MAKE_WRAPPER(8)  MAKE_WRAPPER(9)
MAKE_WRAPPER(10) MAKE_WRAPPER(11) MAKE_WRAPPER(12) MAKE_WRAPPER(13) MAKE_WRAPPER(14)
MAKE_WRAPPER(15) MAKE_WRAPPER(16) MAKE_WRAPPER(17) MAKE_WRAPPER(18) MAKE_WRAPPER(19)
MAKE_WRAPPER(20) MAKE_WRAPPER(21) MAKE_WRAPPER(22) MAKE_WRAPPER(23) MAKE_WRAPPER(24)
MAKE_WRAPPER(25) MAKE_WRAPPER(26) MAKE_WRAPPER(27) MAKE_WRAPPER(28) MAKE_WRAPPER(29)
MAKE_WRAPPER(30) MAKE_WRAPPER(31) MAKE_WRAPPER(32) MAKE_WRAPPER(33) MAKE_WRAPPER(34)
MAKE_WRAPPER(35) MAKE_WRAPPER(36) MAKE_WRAPPER(37) MAKE_WRAPPER(38) MAKE_WRAPPER(39)
MAKE_WRAPPER(40) MAKE_WRAPPER(41) MAKE_WRAPPER(42) MAKE_WRAPPER(43) MAKE_WRAPPER(44)
MAKE_WRAPPER(45) MAKE_WRAPPER(46) MAKE_WRAPPER(47) MAKE_WRAPPER(48) MAKE_WRAPPER(49)
MAKE_WRAPPER(50) MAKE_WRAPPER(51) MAKE_WRAPPER(52) MAKE_WRAPPER(53) MAKE_WRAPPER(54) 
MAKE_WRAPPER(55) MAKE_WRAPPER(56) MAKE_WRAPPER(57) MAKE_WRAPPER(58) MAKE_WRAPPER(59) 
MAKE_WRAPPER(60) MAKE_WRAPPER(61) MAKE_WRAPPER(62) MAKE_WRAPPER(63) MAKE_WRAPPER(64)  
MAKE_WRAPPER(65)  MAKE_WRAPPER(66)  MAKE_WRAPPER(67)  MAKE_WRAPPER(68)
MAKE_WRAPPER(69)  MAKE_WRAPPER(70)  MAKE_WRAPPER(71)  MAKE_WRAPPER(72)  MAKE_WRAPPER(73)
MAKE_WRAPPER(74)  MAKE_WRAPPER(75)  MAKE_WRAPPER(76)  MAKE_WRAPPER(77)  MAKE_WRAPPER(78)
MAKE_WRAPPER(79)  MAKE_WRAPPER(80)  MAKE_WRAPPER(81)  MAKE_WRAPPER(82)  MAKE_WRAPPER(83)
MAKE_WRAPPER(84)  MAKE_WRAPPER(85)  MAKE_WRAPPER(86)  MAKE_WRAPPER(87)  MAKE_WRAPPER(88)
MAKE_WRAPPER(89)  MAKE_WRAPPER(90)  MAKE_WRAPPER(91)  MAKE_WRAPPER(92)  MAKE_WRAPPER(93)
MAKE_WRAPPER(94)  MAKE_WRAPPER(95)  MAKE_WRAPPER(96)  MAKE_WRAPPER(97)  MAKE_WRAPPER(98)
MAKE_WRAPPER(99)  MAKE_WRAPPER(100) MAKE_WRAPPER(101) MAKE_WRAPPER(102) MAKE_WRAPPER(103)
MAKE_WRAPPER(104) MAKE_WRAPPER(105) MAKE_WRAPPER(106) MAKE_WRAPPER(107) MAKE_WRAPPER(108)
MAKE_WRAPPER(109) MAKE_WRAPPER(110) MAKE_WRAPPER(111) MAKE_WRAPPER(112) MAKE_WRAPPER(113)
MAKE_WRAPPER(114) MAKE_WRAPPER(115) MAKE_WRAPPER(116) MAKE_WRAPPER(117) MAKE_WRAPPER(118)
MAKE_WRAPPER(119) MAKE_WRAPPER(120) MAKE_WRAPPER(121) MAKE_WRAPPER(122) MAKE_WRAPPER(123)
MAKE_WRAPPER(124) MAKE_WRAPPER(125) MAKE_WRAPPER(126) MAKE_WRAPPER(127)


WrapperFn wrappers[128] = {
wrapper_0,   wrapper_1,   wrapper_2,   wrapper_3,   wrapper_4,
wrapper_5,   wrapper_6,   wrapper_7,   wrapper_8,   wrapper_9,
wrapper_10,  wrapper_11,  wrapper_12,  wrapper_13,  wrapper_14,
wrapper_15,  wrapper_16,  wrapper_17,  wrapper_18,  wrapper_19,
wrapper_20,  wrapper_21,  wrapper_22,  wrapper_23,  wrapper_24,
wrapper_25,  wrapper_26,  wrapper_27,  wrapper_28,  wrapper_29,
wrapper_30,  wrapper_31,  wrapper_32,  wrapper_33,  wrapper_34,
wrapper_35,  wrapper_36,  wrapper_37,  wrapper_38,  wrapper_39,
wrapper_40,  wrapper_41,  wrapper_42,  wrapper_43,  wrapper_44,
wrapper_45,  wrapper_46,  wrapper_47,  wrapper_48,  wrapper_49,
wrapper_50,  wrapper_51,  wrapper_52,  wrapper_53,  wrapper_54,
wrapper_55,  wrapper_56,  wrapper_57,  wrapper_58,  wrapper_59,
wrapper_60,  wrapper_61,  wrapper_62,  wrapper_63,
wrapper_64,  wrapper_65,  wrapper_66,  wrapper_67,  wrapper_68,
wrapper_69,  wrapper_70,  wrapper_71,  wrapper_72,  wrapper_73,
wrapper_74,  wrapper_75,  wrapper_76,  wrapper_77,  wrapper_78,
wrapper_79,  wrapper_80,  wrapper_81,  wrapper_82,  wrapper_83,
wrapper_84,  wrapper_85,  wrapper_86,  wrapper_87,  wrapper_88,
wrapper_89,  wrapper_90,  wrapper_91,  wrapper_92,  wrapper_93,
wrapper_94,  wrapper_95,  wrapper_96,  wrapper_97,  wrapper_98,
wrapper_99,  wrapper_100, wrapper_101, wrapper_102, wrapper_103,
wrapper_104, wrapper_105, wrapper_106, wrapper_107, wrapper_108,
wrapper_109, wrapper_110, wrapper_111, wrapper_112, wrapper_113,
wrapper_114, wrapper_115, wrapper_116, wrapper_117, wrapper_118,
wrapper_119, wrapper_120, wrapper_121, wrapper_122, wrapper_123,
wrapper_124, wrapper_125, wrapper_126, wrapper_127
};
