"""HD editorial timing. Original animation seconds live in Edit.py."""
# SPDX-License-Identifier: MIT
span9=dict(assembly=36,crossing=16,vault=17,stasis=14,limb=19,nova=9,graze=15,coast=14,
           burn=9,wake=15,shield=7,corehit=10,bowshock=12,strikeice=10,hush=11)
# These exterior takes need the new nozzles in the picture. Never let an
# archive with the same duration silently replace a changed ship.
ship10=frozenset(('assembly','burn','limb','wake','shield','graze','corehit','coast','bowshock','strikeice','hush'))
