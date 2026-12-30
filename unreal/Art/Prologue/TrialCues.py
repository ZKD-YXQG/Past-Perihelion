"""The camera and the rudder. Frame-accurate index to the input trial."""
# SPDX-License-Identifier: MIT
FRAMES=3300
GROUPS=[['感知','Perception'],['检查单','Commissioning'],['轨道试航','Sea trial']]
CUES=[
 (0,1,116,'感知轮廓','Range finding'),
 (290,1,485,'大气边缘','The blue limb'),
 (549,2,815,'逐舱保压','Hold pressure'),
 (1005,2,1085,'六机预热','Warm the six drives'),
 (1212,2,1271,'喷管开度','Nozzle aperture'),
 (1364,2,1468,'偏转测试','Deflection test'),
 (1608,2,1815,'循环水','Water loop'),
 (1877,2,1923,'气体交换','Air exchange'),
 (2128,3,2173,'舰背光学镜','Dorsal optics'),
 (2204,3,2300,'独立环视','Free look'),
 (2324,3,2405,'航向修正','RCS correction'),
 (2476,3,2556,'测距重建','Hull reconstruction'),
 (2718,3,2937,'主机全开','Full throttle'),
 (3025,3,3162,'余热排放','Residual heat')]
GUIDE=[
 [0.43,4.34,'船坞移交测距数据。先有轮廓，再有色彩。','The yard returns ranges first, then colour.'],
 [4.79,8.6,'朝向太阳的一侧更亮。看地球轮廓外的蓝色薄层。','Look for the thin blue atmosphere along the sunlit edge.'],
 [9.32,15.72,'检查九个耐压区的压降和隔离门。','Watch the pressure readings and isolation doors in all nine zones.'],
 [16.91,21.8,'依次点亮主机，喷管调节开度。','The nozzles open as the drives light in sequence.'],
 [22.37,25.85,'姿态喷口和偏转场分别接受测试。','The test continues through the jets and the deflection field.'],
 [27.2,33.86,'沿水路和气路检查还在运转的设备。','Follow the water and air circuits through life support.'],
 [35.61,38.53,'右拖移动舰背镜头。此时姿控没有点火。','Right drag moves the lens. The attitude jets stay off.'],
 [38.99,41.03,'方向输入改变航向。中键回正镜头。','Steering changes the heading. Middle click centres the lens.'],
 [41.6,45.02,'V 切换重建视图，右拖改角度，滚轮变焦。','V switches to the scan. Right drag rotates it. Scroll to zoom.'],
 [45.41,50.07,'持续点火。喷流随推力增长，散热百叶逐排开启。','During the burn the exhaust lengthens and the shutters open in sequence.'],
 [50.45,54.89,'松开空格。百叶在熄火后继续散热。','Release Space. The shutters stay hot after cutoff.']]
