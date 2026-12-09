---
title: The Shaker tier
description: How Shaker is run and its verdicts read, the 10 records with their counts, and what Shakerland's photographs add.
order: 4
---

[Shaker](https://shaker.logonsystem.eu/), Longshot's CRTC acid tests, was written against real machines of every CRTC type and says what their silicon answered. `make test-shaker` runs it on a machine built as one type and sets what it said against a record. `CRTC=1` chooses the type, and `SHAKER=26` the version.

This page says how the tier runs and what its records hold. What single groups show on each type is in [Shaker, group by group](shaker-groups.en.md).

## How the tier runs

- It boots Shaker's disc and reads each module's own menu to find out what it offers.
- It presses every key the menu offers, and turns each group's pages with the space bar until the menu comes back.
- It writes down what the screens show: as text, read through the character table the ROM carries, and as the beam's own path.
- Each group runs in a process of its own, from the machine as its module's menu left it.
- Every sample is read over a picture wiped 2 frames before, so a group reads only what the machine drew for it.
- Each page is watched until 500 frames pass with nothing new on it, and for 1,500 at most.
- A group with a page still drawing then is recorded as cut off at the cap. The mark follows what the group draws, not what it grades.
- A line is read only once it has stood still, so one a group shows for a frame or two is never read.

## How a verdict is read

The verdict is read off each group's own output, because Shaker states it differently in every group. A group is graded only once its convention has been read off its own output, and the rest are recorded until it is.

**The machine's value beside silicon's.** Some groups print both, in 9 different forms:

- 8 keep both values on one line, and 1 puts silicon's on a title and the machine's on the rows beneath it.
- 5 of the 9 never write the word WRONG and leave the disagreement to the two numbers.
- One of those 5 names a value for each CRTC type, and the reader finds the clause that speaks for the machine in front of it.
- Another of the 9 writes silicon's value after the word WRONG, and only where the machine is wrong.

**The word alone.** A few groups make the comparison themselves and print the verdict, naming nothing of silicon's. One of them prints a failure between two x's, `xKOx`, and a plain OK for a pass. In a bracket beside it, it hands the passing outcome to the CRTC types it names.

**A sentence.** One group draws one line where the machine is right and another where it is wrong.

**A picture.** Most groups print a legend and leave the comparison to a picture, and some ask the reader to watch a line flash. These are recorded and not graded.

### Which machine a group speaks for

That is read the same way. A module's menu gives each group to a CRTC type, and most groups honour it by drawing nothing on the others. A few read the type for themselves and grade whichever machine they find. So every group is tried, and the ones whose own screens name this machine are graded whatever the menu said.

## The records

What each group said is set against a copy kept on record, one for each version of Shaker and each CRTC type: 10 in all, `test/shaker27-scoreboard-crtc0.txt` and its 9 fellows. A change to the emulator that moves Shaker's answer moves a line of a file a human has to read before keeping it.

The record keeps an ungraded group's standing and its count of pages, not its pages: a picture that changes moves no line. The screens themselves are written beside the run's own copy, in the build directory, and are compared with nothing.

So the tier passing means one thing only: no line of a record moved. The counts below are each record's own, from its opening lines.

### The standings

A record gives each group one line: its key, Shaker's title for it, and its standing. A group that printed lines the reader can score stands as, say, "8 graded, 0 wrong", with the lines beneath it. The other standings are these, in the records' own words.

- **recorded, ungraded**: the group drew a screen of its own, and said its piece in a picture or a legend, or names silicon's value only where the machine differs from it.
- **showed only the menu**: it got no further than its module's menu. It was run and kept, not skipped.
- **another CRTC type's**: the menu gave it to another type, and nothing it drew named this machine.

A standing ends with the pages the group showed: "and more" where it reached the cap of 48, ", then no answer" where 6 presses in a row changed nothing, and "cut off at the cap" where a page was still drawing when its frames ran out.

### Version 2.7

| Type | Grading themselves | Recorded, ungraded | Another CRTC type's | Lines that agree |
| --- | --- | --- | --- | --- |
| 0 | 11 | 52 | 21 | 132 of 132 |
| 1 | 10 | 59 | 15 | 87 of 87 |
| 2 | 9 | 57 | 16 | 94 of 94 |
| 3 | 7 | 51 | 25 | 75 of 75 |
| 4 | 8 | 52 | 23 | 81 of 81 |

Of its 86 groups, the rest showed only the menu: 2 on types 0 and 1, 4 on type 2, 3 on types 3 and 4.

### Version 2.6

| Type | Grading themselves | Recorded, ungraded | Another CRTC type's | Lines that agree |
| --- | --- | --- | --- | --- |
| 0 | 10 | 51 | 19 | 103 of 103 |
| 1 | 10 | 58 | 12 | 89 of 89 |
| 2 | 9 | 55 | 14 | 94 of 94 |
| 3 | 7 | 49 | 23 | 75 of 75 |
| 4 | 8 | 50 | 21 | 81 of 81 |

Of its 82 groups, the rest showed only the menu: 2 on types 0 and 1, 4 on type 2, 3 on types 3 and 4.

Every line Shaker grades itself on agrees with silicon, on all 10 records. Most of those lines stand past a group's first page. The first two counts of a row add up to the groups a version offers: 86 under 2.7 and 82 under 2.6.

### What the counts do not mean

The counts measure neither how much of the chip is covered nor how much of it is right: they say that the groups able to grade this machine in words found nothing wrong.

- **Types 1 to 4.** The lines are about a chip that is type 0 save the exceptions [the five CRTCs](../cpc/crtc-types.en.md) sets out. Their agreeing says the groups that grade those types find nothing wrong, not that the chip is whole.
- **Lines that leave.** Some groups name silicon's value, or print their verdict, only while the machine is wrong. A line that comes right leaves the tally and does not join its agreements.
- **The boot phase.** One line comes and goes with the phase the disc boots at, and is no evidence either way.
- **The parity the chip wakes on.** Every line Shaker grades comes out the same whichever frame parity the chip wakes on, which was measured. Some of the pictures its ungraded groups draw still move with it.

### The two versions

Two versions are walked: 2.7, and 2.6 before it, which Logon System's [older site](http://logon.system.free.fr/down/shaker26.dsk) still serves.

- [Shakerland's photographs](https://shaker.logonsystem.eu/tests) of real machines are of 2.6 wherever their text can tell the two apart: A (U), which checks R4 and R9, on all 5 types, and C (7), on a type 2's last line. So a photograph is set against the version that drew it.
- A group named by its module and key alone, here and in the code, is 2.7's where a run of it is meant. A photograph of it may be of either version.
- The image of 2.7 pinned is the one the site has served since 18 September 2026, whose module E differs from the image it replaced.

## What only Shaker grades

Where inside a microsecond an instruction ends is graded by B (R) and D (I), and by no test of ours ([the limits](../limits/index.en.md#the-evidence)).

## The photographs

The photographs answer what the records cannot: the groups that say their piece in a picture. A group's photographs are mostly its pages, so each is set beside the same page of a run.

That is done by eye, in surveys no tier repeats, the builds hidden behind letters wherever two were weighed. A claim resting on one is *photographed*, not graded.

The survey covered 1,858 photographs, over 243 pairs of a group and a type.

| Share | What the photographs show |
| --- | --- |
| About half | the machine's page |
| About a quarter | a page that differs, mostly for want of a flywheel |
| A fifth | pages the tier never reaches |
| The rest | nothing that can be read either way |

The monitor here has no flywheel, and [the limits](../limits/index.en.md#the-parts-every-machine-shares) say what that costs.

### Three rules read off them

Three rules [the Compendium](https://shaker.logonsystem.eu/ACCC1.11-EN.pdf) states were read off the photographs, and each is kept with a test of the Compendium's own. None of the three moves a line Shaker grades. Each rule is an entry on the page linked; this is what the photographs show of it.

- **A write to the screen** (ch. 8, [the Amstrad CPC](../cpc/index.en.md)). A (1) is photographed showing a written byte in the microsecond it is written, on every type.
- **No skew on types 1 and 2** (ch. 19.1, [display skew](../cpc/crtc-clock.en.md#display-skew)). A (2) is photographed on both with the border an R8 of 16 bends on types 0, 3 and 4 standing straight.
- **A change of mode** (ch. 9.3, [the Gate Array](../cpc/gate-array.en.md#modes-and-colours)). A (E) is photographed on a type 2 with the edge where its closing line names it, "CRT 0.1.2 >> READABLE MARKER 08 / CRT 3.4 >> R. MARKER 09".
