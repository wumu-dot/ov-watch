target remote :3333
monitor reset halt
load
set $TIM2 = 0x40000000
set $GPIOA = 0x40020000
set $RCC = 0x40023800

# 开时钟
set *(int*)($RCC+0x30) = *(int*)($RCC+0x30) | 1
set *(int*)($RCC+0x40) = *(int*)($RCC+0x40) | 1

# MODER: PA0=10(AF) PA1=01(OUT) PA2=01(OUT) PA3=01(OUT) = 0x54
set *(int*)($GPIOA+0x00) = (*(int*)($GPIOA+0x00) & 0xFFFFFF00) | 0x54
# AFRL: PA0 AF=1(TIM2)
set *(int*)($GPIOA+0x20) = (*(int*)($GPIOA+0x20) & 0xFFFFFFF0) | 1

define chk
  set $o = *(int*)($GPIOA+0x14)
  set $c = *(int*)($TIM2+0x00)
  set $m = *(int*)($GPIOA+0x00)
  printf "PA0=%d(2=AF) PA1=%d(1=OUT) PA2=%d(1=OUT) PA3=%d(1=OUT)\n", $m&3, ($m>>2)&3, ($m>>4)&3, ($m>>6)&3
  printf "EN=%d(0=on) MS=%d(0=full) DIR=%d ", ($o>>2)&1, ($o>>3)&1, ($o>>1)&1
  if $c & 1
    printf "%dHz\n", 84000000/(*(int*)($TIM2+0x28)+1)/(*(int*)($TIM2+0x2C)+1)
  else
    printf "OFF\n"
  end
end

define go
  set *(int*)($GPIOA+0x14) = (*(int*)($GPIOA+0x14) | 2) & 0xFFFFFFF3
  set *(int*)($TIM2+0x28) = 167
  set *(int*)($TIM2+0x2C) = 999
  set *(int*)($TIM2+0x34) = 2
  set *(int*)($TIM2+0x18) = (*(int*)($TIM2+0x18) & 0xFFFFFF80) | 0x0068
  set *(int*)($TIM2+0x20) = *(int*)($TIM2+0x20) | 1
  set *(int*)($TIM2+0x00) = *(int*)($TIM2+0x00) | 0x0081
  chk
end

define slow
  set *(int*)($GPIOA+0x14) = (*(int*)($GPIOA+0x14) | 2) & 0xFFFFFFF3
  set *(int*)($TIM2+0x28) = 8399
  set *(int*)($TIM2+0x2C) = 999
  set *(int*)($TIM2+0x34) = 2
  set *(int*)($TIM2+0x18) = (*(int*)($TIM2+0x18) & 0xFFFFFF80) | 0x0068
  set *(int*)($TIM2+0x20) = *(int*)($TIM2+0x20) | 1
  set *(int*)($TIM2+0x00) = *(int*)($TIM2+0x00) | 0x0081
  chk
end

define off
  set *(int*)($TIM2+0x00) = *(int*)($TIM2+0x00) & 0xFFFFFFFE
  set *(int*)($GPIOA+0x14) = *(int*)($GPIOA+0x14) | 4
  printf "off\n"
end

printf "go → 500Hz全步  slow → 10Hz全步(看单步跳动)\n"
printf "off → 停  chk → 看状态\n"
printf "先 slow, 看电机是否一步一步跳动\n"
