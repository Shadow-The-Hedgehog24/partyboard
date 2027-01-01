/* The compiler's register save and restore helpers, linked into every converted MP10 game (copy of src/REL/mp5/lib/mp5runtime.c,
 * which says why a REL needs its own). */

void _savefpr_14(void);
void _savefpr_15(void);
void _savefpr_16(void);
void _savefpr_17(void);
void _savefpr_18(void);
void _savefpr_19(void);
void _savefpr_20(void);
void _savefpr_21(void);
void _savefpr_22(void);
void _savefpr_23(void);
void _savefpr_24(void);
void _savefpr_25(void);
void _savefpr_26(void);
void _savefpr_27(void);
void _savefpr_28(void);
void _savefpr_29(void);
void _savefpr_30(void);
void _savefpr_31(void);
void _restfpr_14(void);
void _restfpr_15(void);
void _restfpr_16(void);
void _restfpr_17(void);
void _restfpr_18(void);
void _restfpr_19(void);
void _restfpr_20(void);
void _restfpr_21(void);
void _restfpr_22(void);
void _restfpr_23(void);
void _restfpr_24(void);
void _restfpr_25(void);
void _restfpr_26(void);
void _restfpr_27(void);
void _restfpr_28(void);
void _restfpr_29(void);
void _restfpr_30(void);
void _restfpr_31(void);
void _savegpr_14(void);
void _savegpr_15(void);
void _savegpr_16(void);
void _savegpr_17(void);
void _savegpr_18(void);
void _savegpr_19(void);
void _savegpr_20(void);
void _savegpr_21(void);
void _savegpr_22(void);
void _savegpr_23(void);
void _savegpr_24(void);
void _savegpr_25(void);
void _savegpr_26(void);
void _savegpr_27(void);
void _savegpr_28(void);
void _savegpr_29(void);
void _savegpr_30(void);
void _savegpr_31(void);
void _restgpr_14(void);
void _restgpr_15(void);
void _restgpr_16(void);
void _restgpr_17(void);
void _restgpr_18(void);
void _restgpr_19(void);
void _restgpr_20(void);
void _restgpr_21(void);
void _restgpr_22(void);
void _restgpr_23(void);
void _restgpr_24(void);
void _restgpr_25(void);
void _restgpr_26(void);
void _restgpr_27(void);
void _restgpr_28(void);
void _restgpr_29(void);
void _restgpr_30(void);
void _restgpr_31(void);

#ifdef __MWERKS__
asm void Mp7SaveFpr(void)
{
#ifdef __MWERKS__ /* clang-format off */
    nofralloc
    entry _savefpr_14
        stfd fp14,-144(r11)
    entry _savefpr_15
        stfd fp15,-136(r11)
    entry _savefpr_16
        stfd fp16,-128(r11)
    entry _savefpr_17
        stfd fp17,-120(r11)
    entry _savefpr_18
        stfd fp18,-112(r11)
    entry _savefpr_19
        stfd fp19,-104(r11)
    entry _savefpr_20
        stfd fp20,-96(r11)
    entry _savefpr_21
        stfd fp21,-88(r11)
    entry _savefpr_22
        stfd fp22,-80(r11)
    entry _savefpr_23
        stfd fp23,-72(r11)
    entry _savefpr_24
        stfd fp24,-64(r11)
    entry _savefpr_25
        stfd fp25,-56(r11)
    entry _savefpr_26
        stfd fp26,-48(r11)
    entry _savefpr_27
        stfd fp27,-40(r11)
    entry _savefpr_28
        stfd fp28,-32(r11)
    entry _savefpr_29
        stfd fp29,-24(r11)
    entry _savefpr_30
        stfd fp30,-16(r11)
    entry _savefpr_31
        stfd fp31,-8(r11)
        blr
#endif /* clang-format on */
}

asm void Mp7RestoreFpr(void)
{
#ifdef __MWERKS__ /* clang-format off */
    nofralloc
    entry _restfpr_14
        lfd fp14,-144(r11)
    entry _restfpr_15
        lfd fp15,-136(r11)
    entry _restfpr_16
        lfd fp16,-128(r11)
    entry _restfpr_17
        lfd fp17,-120(r11)
    entry _restfpr_18
        lfd fp18,-112(r11)
    entry _restfpr_19
        lfd fp19,-104(r11)
    entry _restfpr_20
        lfd fp20,-96(r11)
    entry _restfpr_21
        lfd fp21,-88(r11)
    entry _restfpr_22
        lfd fp22,-80(r11)
    entry _restfpr_23
        lfd fp23,-72(r11)
    entry _restfpr_24
        lfd fp24,-64(r11)
    entry _restfpr_25
        lfd fp25,-56(r11)
    entry _restfpr_26
        lfd fp26,-48(r11)
    entry _restfpr_27
        lfd fp27,-40(r11)
    entry _restfpr_28
        lfd fp28,-32(r11)
    entry _restfpr_29
        lfd fp29,-24(r11)
    entry _restfpr_30
        lfd fp30,-16(r11)
    entry _restfpr_31
        lfd fp31,-8(r11)
        blr
#endif /* clang-format on */
}

asm void Mp7SaveGpr(void)
{
#ifdef __MWERKS__ /* clang-format off */
    nofralloc
    entry _savegpr_14
        stw r14,-72(r11)
    entry _savegpr_15
        stw r15,-68(r11)
    entry _savegpr_16
        stw r16,-64(r11)
    entry _savegpr_17
        stw r17,-60(r11)
    entry _savegpr_18
        stw r18,-56(r11)
    entry _savegpr_19
        stw r19,-52(r11)
    entry _savegpr_20
        stw r20,-48(r11)
    entry _savegpr_21
        stw r21,-44(r11)
    entry _savegpr_22
        stw r22,-40(r11)
    entry _savegpr_23
        stw r23,-36(r11)
    entry _savegpr_24
        stw r24,-32(r11)
    entry _savegpr_25
        stw r25,-28(r11)
    entry _savegpr_26
        stw r26,-24(r11)
    entry _savegpr_27
        stw r27,-20(r11)
    entry _savegpr_28
        stw r28,-16(r11)
    entry _savegpr_29
        stw r29,-12(r11)
    entry _savegpr_30
        stw r30,-8(r11)
    entry _savegpr_31
        stw r31,-4(r11)
        blr
#endif /* clang-format on */
}

asm void Mp7RestoreGpr(void)
{
#ifdef __MWERKS__ /* clang-format off */
    nofralloc
    entry _restgpr_14
        lwz r14,-72(r11)
    entry _restgpr_15
        lwz r15,-68(r11)
    entry _restgpr_16
        lwz r16,-64(r11)
    entry _restgpr_17
        lwz r17,-60(r11)
    entry _restgpr_18
        lwz r18,-56(r11)
    entry _restgpr_19
        lwz r19,-52(r11)
    entry _restgpr_20
        lwz r20,-48(r11)
    entry _restgpr_21
        lwz r21,-44(r11)
    entry _restgpr_22
        lwz r22,-40(r11)
    entry _restgpr_23
        lwz r23,-36(r11)
    entry _restgpr_24
        lwz r24,-32(r11)
    entry _restgpr_25
        lwz r25,-28(r11)
    entry _restgpr_26
        lwz r26,-24(r11)
    entry _restgpr_27
        lwz r27,-20(r11)
    entry _restgpr_28
        lwz r28,-16(r11)
    entry _restgpr_29
        lwz r29,-12(r11)
    entry _restgpr_30
        lwz r30,-8(r11)
    entry _restgpr_31
        lwz r31,-4(r11)
        blr
#endif /* clang-format on */
}
#endif
