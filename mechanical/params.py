"""桌面 Token 终端 —— 结构参数（全部尺寸单位 mm）

坐标系约定（器件坐标系 / device frame）：
    原点 = PCB 左下角
    +X 向右，+Y 向上，+Z 从板正面指向使用者（也就是说 Z 就是机身厚度方向）
所有零件先在器件坐标系里建，最后统一做 12° 后仰变换。
"""

from math import tan, radians

# ---------------------------------------------------------------- PCB
BOARD_W = 99.0
BOARD_H = 94.0
BOARD_T = 1.6
BOARD_R = 4.0
BOARD_Z = 19.0                      # PCB 正面到外壳前面的距离（见 Z 向堆叠）

# 4 个 Ø2.2 安装孔（从 Gerber 钻孔文件反算，已减去板框偏移 0.149/0.089）
MOUNT_HOLES = (
    (2.206, 90.279),
    (97.120, 90.279),
    (2.264, 3.665),
    (96.993, 3.665),
)
MOUNT_HOLE_D = 2.2

# ---------------------------------------------------------------- 显示屏 GDEY042T81
DISP_W = 103.0
DISP_H = 78.5
DISP_T = 1.1
DISP_X0 = (BOARD_W - DISP_W) / 2.0   # -2.0
DISP_Y0 = 0.0
ACT_W = 84.8                          # 可视区
ACT_H = 63.6

# ---------------------------------------------------------------- Z 向堆叠
FRAME_T = 2.5               # 前壁厚
DISP_RECESS = 1.4           # 屏前面比外壳前面低多少
Z_DISP_BACK = FRAME_T       # 屏背面 = 2.5
Z_PCB_FRONT = BOARD_Z       # 19.0
Z_PCB_BACK = BOARD_Z + BOARD_T          # 20.6
Z_CAVITY_BACK = 34.0        # 后壳内底面
BACK_T = 4.0                # 后盖厚度（加厚，留出支架收纳槽）
Z_BODY_BACK = Z_CAVITY_BACK + BACK_T    # 38.0

# ---------------------------------------------------------------- 外壳
WALL = 2.5
CASE_W = 109.0
CASE_H = 106.0
CASE_X0 = (BOARD_W - CASE_W) / 2.0      # -5.0
CASE_X1 = CASE_X0 + CASE_W              # 104.0
CASE_Y0 = -7.0
CASE_Y1 = CASE_Y0 + CASE_H              # 99.0
CORNER_R = 12.0             # 正面大圆角（Echo Show / 智能屏语言）
FRONT_EDGE_R = 2.5          # 前缘倒圆，弱化切削感
BACK_EDGE_R = 2.0           # 后盖后缘倒圆

# 后仰角度
TILT_DEG = 12.0

# ---------------------------------------------------------------- 旋钮 EC11
ENC_X, ENC_Y = 14.583, 86.342
ENC_BODY = 12.0             # 本体 12×12
ENC_SHAFT_D = 6.0
ENC_HEIGHT = 22.0           # 轴尖到 PCB 正面的距离（本体 7 + 轴 15）
KNOB_D = 14.0
KNOB_H = 6.5
KNOB_TOP_FILLET = 1.5       # 顶缘大倒角，白色塑料件
KNOB_BORE = 6.2
KNOB_RECESS_D = 14.6        # 前面板上的沉孔
KNOB_RECESS_DEPTH = 1.0

# ---------------------------------------------------------------- AHT10
AHT_X, AHT_Y = 49.978, 84.526
AHT_W, AHT_H, AHT_D = 12.6, 13.5, 10.0   # 模块大致外形
VENT_SLOTS = 7              # 额头一排小圆孔（原竖槽改为孔阵，更像大厂）
VENT_HOLE_D = 1.6
VENT_SLOT_W = 1.4           # 保留：旧竖槽尺寸，暂不使用
VENT_SLOT_H = 9.0
VENT_PITCH = 3.2
VENT_Y = 87.0

# ---------------------------------------------------------------- ESP32-S3 SuperMini
MCU_X, MCU_Y = 86.459, 47.188
MCU_W, MCU_H, MCU_T = 22.5, 18.0, 1.2
MCU_H_STACK = 10.0          # 含排针的总高度
USB_W, USB_H = 9.0, 3.2     # USB-C 开口
USB_Y = 47.2
USB_Z = 12.5                # 开孔中心高度（SuperMini 装在排母上，位置偏前）

# ---------------------------------------------------------------- 电池 52×35×12
BAT_W, BAT_H, BAT_T = 52.0, 35.0, 12.0
BAT_X, BAT_Y = 23.5, 17.5   # 左下角
BAT_Z0 = 21.6               # 电池前面（让开 PCB 背面焊点和螺钉头）
BAT_Z1 = BAT_Z0 + BAT_T     # 33.6

# ---------------------------------------------------------------- 驱动板（直插 H3）
DRV_W, DRV_T, DRV_H = 26.0, 1.0, 14.0
DRV_X, DRV_Y = 49.9, 45.98  # H3 中心
DRV_HEADER_Z = 8.5          # 排针插座本体高度

# ---------------------------------------------------------------- 螺钉
SCREW_PCB = "M2 x 6"        # PCB 固定
SCREW_CASE = "M2 x 15"      # 前后壳（用户实物：M2、算头 15mm）
PILOT_PCB = 1.6             # M2 自攻底孔
PILOT_CASE = 1.7            # M2 自攻底孔（M2 实物，原按 M2.5 开的 2.1 收小）

# ---------------------------------------------------------------- 折叠支架
STAND_W = 62.0              # 支腿宽
STAND_L = 36.0              # 支腿长（从铰链轴到末端；缩短给低档卡槽让位）
STAND_T = 2.4               # 板厚
STAND_R = 3.0               # 板四角圆角
STAND_GAP = 0.3             # 收纳槽单边间隙
STAND_RECESS = STAND_T + 0.3   # 槽深
STAND_HINGE_Y = 2.0         # 铰链轴中心 Y（背面底部）
STAND_HINGE_Z = 36.8        # 铰链轴中心 Z
HINGE_PIN_D = 2.8           # 支腿凸轴直径
HINGE_PIN_L = 3.2           # 凸轴伸出长度
HINGE_HOLE_D = 3.2          # 后盖轴孔直径
STAND_OPEN_DEG = 87.0       # 装配/渲染用的展开角（三档的中档）
STAND_OPEN_DEGS = (75.0, 87.0, 99.0)   # 三档翻板展开角

# ---- 撑杆（strut）：翻板 + 撑杆 + 卡槽构成三角，铰链不受弯矩 ----
STRUT_W = 8.0               # 撑杆宽
STRUT_T = 3.0               # 撑杆厚
STRUT_L = 58.0              # 撑杆长（铰接点到卡头中心）
STRUT_HINGE_D = 34.0        # 铰接点距翻板铰链轴的距离（沿翻板，靠近末端）
STRUT_SLOT_W = 26.0         # 背面卡槽宽
STRUT_SLOT_H = 4.0          # 卡槽高（容纳卡头）
STRUT_SLOT_Y = 54.0         # 中档卡槽中心 Y（实际由弧线反算）
STRUT_EAR_X = 6.0           # 翻板上两个铰接耳的间距（半距）

TAN_TILT = tan(radians(TILT_DEG))
