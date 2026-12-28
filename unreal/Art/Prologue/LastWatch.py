"""The final three crew are already in the *same* 07 gallery as the tracking shot.
The same curved filter clears for the neurological check and switches to
an opaque state when the hoses and biosensors have stabilised.
"""
load('Deck')
load('Medical')
s.render.use_motion_blur=False
def rail8(t):
    x=16.351+6.976*t
    turn=ease((t-.742)/.258)
    return (x,-.677-.533*t,1.947+.073*t),(x+1.319-.885*turn,-2.71,1.87+.032*t),28.7+7.17*t,1.431-1.662*t
camera(rail8,aperture=6.3)
