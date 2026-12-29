"""Seconds in the eight-second wake shot after the bridge transfer."""
# SPDX-License-Identifier: MIT
INCOMING=.043
ACQUIRE=2.381
STRIKE=2.143
CONTACT=2.95
BUS=(3.677,3.909,4.212,4.54,4.818,5.075)
SUNRISE=6.211
def gate_time(i):return BUS[i]
assert INCOMING<STRIKE<ACQUIRE<CONTACT<BUS[0]<BUS[-1]<SUNRISE<8
