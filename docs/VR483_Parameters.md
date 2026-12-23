# VR-483 Air Distributor Parameter Reference

## Abbreviations

| Abbreviation | Russian | English |
|-------------|---------|---------|
| BP | ТМ — Тормозная магистраль | Brake Pipe |
| BC | ТЦ — Тормозной цилиндр | Brake Cylinder |
| SR | ЗР — Запасный резервуар | Auxiliary Reservoir |
| MC | МК — Магистральная камера | Main Chamber (connected to BP) |
| WC / RK | РК — Рабочая камера | Working Chamber |
| SC / ZK | ЗК — Золотниковая камера | Spool Chamber |
| ADC / KDR | КДР — Каналы дополнительной разрядки | Additional Discharge Channel |
| FL | ПМ — Питательная магистраль | Feed Line (Main Reservoir pipe) |
| ER | УР — Уравнительный резервуар | Equalising Reservoir |
| MR | ГР — Главный резервуар | Main Reservoir |
| IL | ИМ — Импульсная магистраль | Impulse Line |
| KRM | КРМ — Кран машиниста | Driver's Brake Valve |
| KVT | КВТ — Кран вспомогательного тормоза | Auxiliary Locomotive Brake Valve |
| VR | ВР — Воздухораспределитель | Air Distributor |
| SA-3 | СА-3 — Советская автосцепка, тип 3 | Soviet Automatic Coupler type 3 |
| tf | тс — тонна-сила | Ton-force (1000 kgf = 9806.65 N) |

## Mode Switches

| Field | Values | Description |
|-------|--------|-------------|
| `switchProfile` | 0 — mountain, 1 — flat | Terrain profile mode selector |
| `switchPayload` | 0 — empty, 1 — medium, 2 — loaded | Wagon load mode selector |

## Chamber Volumes (`v[]`, m³)

| Index | XML Name | Default | Description |
|-------|----------|---------|-------------|
| `RK` (0) | `v0` | 0.006 | Working chamber (РК) |
| `ZK` (1) | `v1` | 0.0045 | Spool chamber (ЗК) |
| `KDR` (2) | `v2` | 0.0005 | Additional discharge channel (КДР) |

## Flow Conductance Coefficients (`k[]`)

| Index | XML Name | Default | Diameter, mm | Description |
|-------|----------|---------|-------------|-------------|
| `K_SR_REFILL` (0) | `k0` | 0.00013 | 1.3 | Check valve for SR charging from BP |
| `K_PLUNGER` (1) | `k1` | 0.00003 | 0.7 | Plunger channel (MC↔SC) |
| `K_SOFTNESS` (2) | `k2` | 0.00005 | 0.9 | Softness valve (MC↔SC) |
| `K_SIDE_HOLE` (3) | `k3` | 0.00020 | 0.55 | Side hole between SC and WC in main piston body |
| `K_RK_PROFILE` (4) | `k4` | 0.00002 | 0.6 | Channel between WC and profile switch diaphragm |
| `K_MK_DISCHARGE` (5) | `k5` | 0.004 | 6×2.0 | Additional MC discharge into ADC |
| `K_ZK_KDR_EXTRA` (6) | `k6` | 0.001 | 3×1.2 | Additional SC discharge into ADC |
| `K_BC_PREFILL` (7) | `k7` | 0.001 | — | Pre-fill of BC from ADC (equalising piston) |
| `K_BC_DISCHARGE` (8) | `k8` | 0.001 | 2.8 | Atmospheric axial channel of equalising piston |
| `K_KDR_EXTRA` (9) | `k9` | 0.00004 | 0.9 | ADC atmospheric valve |
| `K_BC_FILL_FAST` (10) | `k10` | 0.012 | 4×3.0 | Fast BC filling (main piston stem) |
| `K_BC_FILL_SLOW` (11) | `k11` | 0.004 | 1.7 | Slow BC filling (main piston stem) |
| `K_MK_PLUNGER` (12) | `k12` | 0.0 | 0.3 | Additional MC-plunger channel (VR-483M modification) |

## Threshold Pressures (`p[]`, MPa)

### Softness Valve and Profile Switch

| Index | XML Name | Default | Description |
|-------|----------|---------|-------------|
| `P_SOFTNESS` (0) | `p0` | 0.350 | SC–ADC pressure difference for softness valve opening |
| `P_RK_PROFILE` (1) | `p1` | 0.250 | WC pressure for profile switch diaphragm actuation (flat mode) |

### Diaphragm Positions (MC–SC pressure difference `z_d = P_BP - P_ZK`)

| Index | XML Name | Default | Description |
|-------|----------|---------|-------------|
| `P_MK_ZK_PLUNGER` (2) | `p2` | 0.009 | Start of MC↔SC (and MC↔WC in flat mode) via plunger |
| `P_ZK_RK_PLUNGER` (3) | `p3` | 0.008 | Start of SC↔WC in flat mode via plunger |
| `P_ZK_DISCHARGE` (4) | `p4` | –0.008 | Start of SC discharge into ADC via plunger |
| `P_MK_DISCHARGE` (5) | `p5` | –0.009 | Start of additional MC discharge into ADC |
| `P_KDR_DISCHARGE` (6) | `p6` | –0.012 | Start of additional ADC discharge via atmospheric valve |
| `P_ZK_KDR_EXTRA` (7) | `p7` | –0.013 | Start of additional SC discharge into ADC |

### Additional Discharge Cuff

| Index | XML Name | Default | Description |
|-------|----------|---------|-------------|
| `P_MK_KDR_EXTRA` (8) | `p8` | 0.200 | MC–ADC pressure difference for additional discharge cuff lift |
| `P_KDR_EXTRA` (9) | `p9` | 0.350 | ADC pressure for atmospheric valve lift without diaphragm pusher |

### Main Piston Positions (WC–SC pressure difference `z_gp = P_RK - P_ZK`)

| Index | XML Name | Default | Description |
|-------|----------|---------|-------------|
| `P_RK_ZK_SHUTOFF` (10) | `p10` | 0.025 | Main piston separates WC and SC |
| `P_BC_FILL_BEGIN` (11) | `p11` | 0.030 | Piston closes ADC, fast BC filling begins |
| `P_BC_FILL_SLOW` (12) | `p12` | 0.040 | Slow BC filling begins |
| `P_BC_FILL_MAX` (13) | `p13` | 0.120 | Main piston at extreme position |

### Equalising Piston Springs

| Index | XML Name | Default | Description |
|-------|----------|---------|-------------|
| `P_SPRING_MAIN_BEGIN` (14) | `p14` | 0.060 | Equivalent pressure of main spring at BC fill start |
| `P_SPRING_MAIN_MAX` (15) | `p15` | 0.180 | Equivalent pressure of main spring at extreme position |
| `P_SPRING_LOAD_BEGIN` (16) | `p16` | 0.010 | Equivalent pressure of loaded-mode spring at BC fill start |
| `P_SPRING_LOAD_MAX` (17) | `p17` | 0.230 | Equivalent pressure of loaded-mode spring at extreme position |

## Sensitivity Coefficients (`A[]`)

| Index | XML Name | Default | Description |
|-------|----------|---------|-------------|
| `A_SR_REFILL` (0) | `A0` | 50.0 | SR charging flow restriction from BP |
| `A_PLUNGER` (1) | `A1` | 8.0 | Plunger flow restriction (MC↔SC, MC↔WC in flat mode) |
| `A_SOFTNESS` (2) | `A2` | 200.0 | Softness valve flow restriction (MC↔SC) |
| `A_ZK_DISCHARGE` (3) | `A3` | 200.0 | Diaphragm position for SC→ADC discharge via plunger |
| `A_MK_DISCHARGE` (4) | `A4` | 5.0 | Additional MC→ADC discharge valve lift |
| `A_ZK_KDR_EXTRA` (5) | `A5` | 100.0 | Diaphragm position for additional SC→ADC discharge |
| `A_KDR_DISCHARGE` (6) | `A6` | 100.0 | Diaphragm position for additional ADC→atmosphere discharge |
| `A_DIFF_BC_FILL` (7) | `A7` | 2.0 | Force difference on equalising piston for BC filling |
| `A_DIFF_BC_EMPTY` (8) | `A8` | 10.0 | Force difference on equalising piston for BC emptying |

## Solver Parameters (from XML)

| Parameter | Default | Description |
|-----------|---------|-------------|
| `Order` | 3 | ODE system order (3 chambers) |
| `SubStepNum` | 1 | Number of sub-steps |
| `Solver` | euler | ODE solver used |
