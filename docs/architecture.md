---
title: "Architecture"
description: "Hardware and firmware architecture overview."
---

# Architecture

## Hardware

Gate Driver H-Bridge (GDHB) motor control slice (4-layer PCB). One A4957 full-bridge gate driver switches four N-channel MOSFETs.

## Firmware

A PlatformIO sketch in `firmware/`, only for the bench: it ramps the bridge up and down for the
[power-up page](testing.md). It has not run on hardware.
