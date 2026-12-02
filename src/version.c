/* The differences between versions, as data (docs/versions.md). */
#include <stdlib.h>
#include <string.h>

#include "aspsx.h"

static const struct aspsx_version versions[] = {
    {
        .name = "1.05",
        .id = 105,
        .banner = M_PSY_Q_ASPSX_VERSION_105,
        .dgroup = 0x16F4,
        .buf_size = 0x2000,
        .spill_at = 0x1E00,
        .obj_flush = 0x3F00,
    },
    {
        .name = "1.07",
        .id = 107,
        .banner = M_PSY_Q_ASPSX_VERSION_107,
        .dgroup = 0x1707,
        .li_float = true,
        .file_escapes = true,
        .fn_records_need_g = true,
        .fn_first_only = true,
        .opt_u = true, /* -u accepted (sets an unused flag) */
        .buf_size = 0x2000,
        .spill_at = 0x1E00,
        .obj_flush = 0x3F00,
    },
    {
        .name = "2.21",
        .word_at_10h = 0xB866,
        .id = 221,
        .banner = "\r\nPsy-Q ASPSX version 2.21\r\n\r\n",
        .dgroup = 0x1707, /* (no DGROUP in the 32-bit versions) */
        .li_float = true,
        .file_escapes = true,
        .fn_records_need_g = true,
        .opt_u = true,
        .counter_ids = true,
        .ctors = true,
        .full_names = true,
        .cop_operands = true,
        .indented_labels = true,
        .libc_floats = true,
        .lcomm_align4 = true,
        .def_size_short = true,
        .all_blank_runs = true,
        .code_chain = true,
        .buf_size = 0x8000,
        .spill_at = 0x7E00,
        .obj_flush = 0x3800,
        .ops_2x = true,
        .dirs_2x = true,
        .usage = "Psy-Q ASPSX version 2.21\r\n\r\nCopyright (c) 1988-1994 S.N. "
                 "Systems Software "
                 "Limited,  all rights reserved\r\n\r\nusage : aspsx [-option "
                 "...] inputfile\r\n\r\n",
        .gp_rel = true,
    },
    {
        .name = "2.34",
        .word_at_10h = 0x9090,
        .id = 234,
        .banner = "\r\nPsy-Q ASPSX version 2.34\r\n\r\n",
        .dgroup = 0x1707,
        .li_float = true,
        .file_escapes = true,
        .fn_records_need_g = true,
        .opt_u = true,
        .counter_ids = true,
        .ctors = true,
        .full_names = true,
        .cop_operands = true,
        .indented_labels = true,
        .libc_floats = true,
        .lcomm_align4 = true,
        .def_size_short = true,
        .all_blank_runs = true,
        .code_chain = true,
        .buf_size = 0x8000,
        .spill_at = 0x7E00,
        .obj_flush = 0x3800,
        .keep_obj = true,
        .mem_lo_in_insn = true,
        .hazards = true,
        .semicolon_same_line = true,
        .ops_2x = true,
        .dirs_2x = true,
        .imm_after_align_bug = true,
        .imm_neg_late = true,
        .align_fill = true,
        .usage = "Psy-Q ASPSX version 2.34\r\n\r\nCopyright (c) 1988-1994 S.N. "
                 "Systems Software "
                 "Limited,  all rights reserved\r\n\r\nusage : aspsx [-option "
                 "...] inputfile\r\n\r\n",
        .gp_rel = true,
        .group_gp_section = true,
        .opt_0 = true,
        .strtod_234 = true,
        .tail_space = true,
    },
    {
        .name = "2.56",
        .id = 256,
        .banner = "\r\nPsy-Q ASPSX version 2.56\r\n\r\n",
        .dgroup = 0x1707,
        .li_float = true,
        .file_escapes = true,
        .fn_records_need_g = true,
        .opt_u = true,
        .counter_ids = true,
        .ctors = true,
        .full_names = true,
        .cop_operands = false, /* 2.56: every register operand is checked */
        .indented_labels = true,
        .libc_floats = true,
        .lcomm_align4 = true,
        .def_size_short = true,
        .all_blank_runs = true,
        .code_chain = true,
        .buf_size = 0x8000,
        .spill_at = 0x7E00,
        .obj_flush = 0x3800,
        .mem_lo_in_insn = true,
        .hazards = true,
        .semicolon_same_line = true,
        .text_mode_out = true,
        .path_case = true,
        .li_signed_first = true,
        .local_99 = true,
        .cop_kinds = true,
        .fp_regs = true,
        .ops_2x = true,
        .macro_warns = true,
        .delay_errors = true,
        .unary_one_operand = true,
        .dirs_2x = true,
        .dirs_256 = true,
        .opt_m = true,
        .tlb_ops = true,
        .fmask = true,
        .imm_neg_late = true,
        .align_fill = true,
        .usage = "Psy-Q ASPSX version 2.56\r\n\r\nCopyright (c) 1988-1996 S.N. "
                 "Systems Software "
                 "Limited,  all rights reserved\r\n\r\nusage : aspsx [-option "
                 "...] inputfile\r\n\r\n",
        .gp_rel = true,
        .group_gp_section = true,
        .opt_0 = true,
        .strtod_234 = true,
        .cop2_window = true,
        .branch_record = true,
        .tail_space = true,
    },
};

/* "1.05" or "105"; NULL for an unknown version */
const struct aspsx_version* find_version(const char* name) {
    for (size_t k = 0; k < sizeof versions / sizeof *versions; k++)
        if (strcmp(name, versions[k].name) == 0 ||
            strtol(name, NULL, 10) == versions[k].id)
            return &versions[k];
    return NULL;
}
