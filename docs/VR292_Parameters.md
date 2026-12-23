# VR-292 Air Distributor Parameter Reference

## Abbreviations

| Abbreviation | Russian | English |
|-------------|---------|---------|
| BP | ТМ — Тормозная магистраль | Brake Pipe |
| BC | ТЦ — Тормозной цилиндр | Brake Cylinder |
| SR | ЗР — Запасный резервуар | Auxiliary Reservoir |
| MC | МК — Магистральная камера | Main Chamber |
| ADC / KDR | КДР — Камера дополнительной разрядки | Additional Discharge Chamber |
| FL | ПМ — Питательная магистраль | Feed Line (Main Reservoir pipe) |

## Mode Switches

| Field | Values | Description |
|-------|--------|-------------|
| `long_train_mode` | 0 — short train (К), 1 — long train (Д), 2 — emergency accelerator off (УВ) | Long train mode selector |

## Chamber Volume

| Field | XML Name | Default | Description |
|-------|----------|---------|-------------|
| `Vkd` | `Vkd` | 1.0e-3 m³ | Additional discharge chamber (ADC) volume |

## Spool Valve Parameters

| Field | XML Name | Default | Description |
|-------|----------|---------|-------------|
| `disjunction_z_eps` | `disjunction_z_eps` | 0.03 MPa | Conditional delay of main piston and isolating spool due to friction (relative to SR–BP pressure difference) |
| `main_z_eps` | `main_z_eps` | 0.02 MPa | Conditional clearance of main spool relative to main piston (idle stroke of main piston without spool movement) |

## Threshold Pressures (`p[]`, MPa)

| Index | XML Name | Default | Description |
|-------|----------|---------|-------------|
| `p[0]` | `p0` | 0.05 | BP–BC pressure difference threshold for emergency accelerator blow-off valve operation |
| `p[1]` | `p1` | 0.005 | SR–BP pressure difference at which the piston disconnects SR from BP and braking begins |
| `p[2]` | `p2` | –0.02 | SR–BP pressure difference at which the piston land lifts from the bushing, starting fast SR charging |
| `p[3]` | `p3` | 0.01 | End of release position of main spool (SR–BP difference); BC and ADC disconnect from atmosphere, braking begins |
| `p[4]` | `p4` | 0.017 | Start of emergency position of main spool (SR–BP difference); ADC and BC control ceases, emergency accelerator valve trips |
| `p[5]` | `p5` | 0.001 | Dead zone of spool positions where isolating spool isolates ADC |

## Flow Coefficients (`K[]`)

| Index | XML Name | Default | Description |
|-------|----------|---------|-------------|
| `K[0]` | `K0` | 1.0e-3 | BP discharge to atmosphere through blow-off valve |
| `K[1]` | `K1` | 1.0e-3 | BP–SR flow through two 2.0 mm holes in piston land |
| `K[2]` | `K2` | 0.8e-3 | Additional BP–SR flow through gap between piston land and bushing (fast SR charging), limited by three 1.25 mm holes |
| `K[3]` | `K3` | 3.0e-3 | BP–ADC flow |
| `K[4]` | `K4` | 2.0e-3 | ADC discharge to atmosphere |
| `K[5]` | `K5` | 5.0e-3 | BC filling flow during service braking |
| `K[6]` | `K6` | 5.0e-3 | BC filling flow during emergency braking in short train mode (К) |
| `K[7]` | `K7` | 2.0e-3 | BC filling flow during emergency braking in long train modes (Д, УВ) |
| `K[8]` | `K8` | 2.0e-3 | BC release flow |

## Sensitivity Coefficients (`A[]`)

| Index | XML Name | Default | Description |
|-------|----------|---------|-------------|
| `A[0]` | `A0` | 200 | Sensitivity to closing of emergency accelerator blow-off valve |
| `A[1]` | `A1` | 200 | Sensitivity to gap between piston land and bushing for fast SR charging |
| `A[2]` | `A2` | 200 | Sensitivity to spool position difference for ADC control and BC flow shutoff |

## Solver Parameters

| Parameter | Default | Description |
|-----------|---------|-------------|
| `Order` | 1 | ODE system order (1 chamber — ADC pressure) |
| `SubStepNum` | 1 | Number of sub-steps |
| `Solver` | euler | ODE solver used |
