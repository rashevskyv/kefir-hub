# Battery calibration

!!! warning "Experimental feature"
    Battery calibration is an experimental feature. You run it at your own risk.

Battery calibration finds the real empty point of the battery and sets the fuel gauge zero. The wizard is in Kefir Hub: see [System tools](system-tools.md#battery-calibration). The guide below is an interactive simulator, not the real console. It still shows an earlier order of the steps, so follow the screens on the console where they differ.

**Where:** [[Tools]] → [[Tools]] → [[Battery calibration]]

<iframe src="../battery-wizard/index.html?lang=en&v=26" title="Battery calibration screens" width="100%" height="860" style="border:0;max-width:100%"></iframe>

[Open the guide full screen](../battery-wizard/index.html?lang=en)

## Why the cut-off counts, not the percent

The percent on the screen is not a safe guide. The console may switch off at 35 %, or keep showing 0 % for an hour. The wizard therefore drains until the console itself switches off under load, and sets the zero at that point.

## Run the calibration

Open [[Tools]] → [[Tools]] → [[Battery calibration]], read the two intro pages and press **A** on [[Start calibration]]. Kefir Hub first saves a backup of the fuel gauge and shows the name of the file in `/config/kefir/battery/`.

The wizard has five steps. The road map at the foot of each page shows where you are. A finished step is green and has a tick. The progress is kept on the microSD card, so you can close Kefir Hub, use the console and come back later.

If a page has more text than fits on the screen, scroll it with the **D-pad** or a stick.

### Step 1: reset the gauge

Open [[1. Reset the gauge]]. You can do this at any charge level. Kefir Hub saves a backup and writes the factory battery model. The gauge forgets what it learned before.

### Step 2: drain the battery, set the zero, charge

1. Open [[2. Cycle 1: drain, the zero, charge]] and press **A** on [[Start the drain]]. The charger can stay in, because Kefir Hub cuts its input. If Kefir Hub asks you to take it out, do that. Take the console out of the dock: in the dock the drain is paused.
2. Leave the console alone. It drains at full load and full brightness. From a real 10 % (measured by voltage, not by the gauge) the load and the brightness go down step by step, so the last part is slow. The [[Load:]] field shows [[Maximum]], a percentage or [[Off]].
3. After 3 minutes without input the screen saver starts. Press **−** to start it at once. On an OLED screen it is almost white, because lit pixels use power. On an LCD screen it is black with the backlight at 100 %.
4. Wait until the console switches off by itself, at about 3.1 V. Do not switch it off by hand: only a real switch-off gives the zero.
5. Plug the charger in right away and press **POWER**. An empty console may not start for 10–20 minutes. This is normal.
6. Open Kefir Hub. It takes the last voltage before the switch-off and writes it into the gauge as 0 %. The page shows [[The console switched off at]] with the voltage, and [[Written into the gauge: this voltage is now 0 %.]].
7. The charge page opens after 10 seconds. Leave the charger in until the page shows 100 %. The cycle then counts by itself.

The console can charge while Kefir Hub is closed. This does not harm the calibration.

**If something goes differently:**

- **The console went to sleep.** A sleep is not a switch-off. Press **POWER** once, and the drain goes on.
- **Kefir Hub asks you to take the charger out.** This happens only near empty, or after a sleep in which the console charged. Take it out, and plug it in again after the switch-off.
- **The zero was not written.** The switch-off voltage must be between 2.80 V and 3.40 V. Press **A** to start the drain again.
- **The charge ended below 100 %.** Leave the charger in. Kefir Hub waits until the gauge shows 100 %.
- **"[[This cycle is not counted yet. The battery is full, but the Hub has no record that the console switched off at the end of this drain.]]"** Choose [[Drain again]].

### Step 3: the second cycle

Open [[3. Cycle 2: drain, charge]]. Drain and charge the battery in the same way. This time Kefir Hub sets no new zero.

### Step 4: read the report

[[4. Report]] shows the zero, the learned capacity against the design capacity, and the [[Verdict]]. Look at [[The checks]]:

- [[Charge counted from the switch-off to full]]: the counted charge must match the learned capacity within 7 %. If it does not, you see [[The gauge did not learn right: start the calibration over.]]
- [[The gauge at cycle 2's switch-off]]: 3 % or less means that the zero is right.

If both checks pass and the capacity is low, the battery is worn. A calibration cannot repair it.

### Step 5: transfer

[[5. Transfer to the other systems]] writes the calibration to the other system on this console. The next section shows how.

## Move the calibration to the other system

sysMMC and emuMMC each keep their own copy of the battery values. After the report, Kefir Hub records the calibration on the microSD card, so the other system can take it.

With Kefir on the card:

1. On the page [[5. Transfer to the other systems]] press **A** and choose [[Restart]]. [[Later]] leaves everything as it is.
2. Kefir Hub turns Semi-stock on by itself, and the console restarts into sysMMC.
3. In sysMMC hold **R** and open the Album. Keep **R** held until Kefir Hub starts. It finishes the transfer by itself.
4. Choose [[Restart]] to go back to emuMMC. Kefir Hub turns Semi-stock off. If you choose [[Stay here]], Semi-stock stays on until you turn it off with the Semi-Stock Status package.

The automatic restart needs the file `/config/semistock/restore.te`, which comes with Kefir. Without it, start the other system yourself and open Kefir Hub there. The calibration moves by itself, and Kefir Hub shows a message. Another emuMMC takes it in the same way.

A calibration that failed a check in the report is not transferred.

## Problems
**The console does not start after a cut-off.** This is normal: the battery is empty. Plug in the charger and let the console lie on it for a while. As soon as it starts, open Kefir Hub at once.

**The calibration was not moved.** The Hub keeps the marker when the write fails, or when the other system has a newer calibration or another battery model. Open the other system once more after the cause is fixed.
