"""HD editorial timing. Original animation seconds live in Edit.py."""
# SPDX-License-Identifier: MIT
span9=dict(assembly=36,crossing=16,vault=17,stasis=14,limb=19,nova=9,graze=15,coast=14,
           burn=9,wake=15,shield=7,interrupt=15,sentience=8,corehit=10,bowshock=12,strikeice=10,hush=11)
# Camera rolls redeveloped for Relay. A shared source name is necessary:
# both sides of the bridge cut are different exposures on one negative.
RELAY_SHOTS=frozenset(('assembly','burn','limb','wake','shield','interrupt','sentience',
                       'graze','corehit','coast','bowshock','strikeice'))
assert sum(span9[s] for s in RELAY_SHOTS)==170
