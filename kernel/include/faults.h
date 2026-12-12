#ifndef __MERCURY__FAULTS_H
#define __MERCURY__FAULTS_H

#include <hardware/interrupts.h>

// I have decided to create a separate handler for each exception so I can easily add specific handlers

void handle_de(CPUState* cpu);
void handle_db(CPUState* cpu);
void handle_nmi(CPUState* cpu);
void handle_bp(CPUState* cpu);
void handle_of(CPUState* cpu);
void handle_br(CPUState* cpu);

void handle_ud(CPUState* cpu);

void handle_nm(CPUState* cpu);
void handle_df(CPUState* cpu);
void handle_ts(CPUState* cpu);
void handle_np(CPUState* cpu);
void handle_ss(CPUState* cpu);

void handle_gp(CPUState* cpu);
void handle_pf(CPUState* cpu);

void handle_mf(CPUState* cpu);
void handle_ac(CPUState* cpu);
void handle_mc(CPUState* cpu);
void handle_xm(CPUState* cpu);
void handle_ve(CPUState* cpu);
void handle_cp(CPUState* cpu);
void handle_hv(CPUState* cpu);
void handle_vc(CPUState* cpu);
void handle_sx(CPUState* cpu);

void terminate_or_panic(const char* reason, CPUState* cpu);

#endif
