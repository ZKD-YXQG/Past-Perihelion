"""Static cover art for the main frame and local package."""
load('Drydock')
key=(-.481,.894,.416)
sun(key,(1.,.86,.681),6.93,.53)
sun((-.113,-.921,.366),(.239,.549,1.),1.291,9.1)
sun((-.421,.798,-.362),(.234,.464,1.),1.94,17.7)
earth((.772,.633,-.274),key,-.597,-.19)
refit(ship,F);load('Outrigger')
ship.rotation_euler=(.083,-.013,-.138)
sun((-.976,.064,.161),(.98,.812,.596),2.06,2.44)
s.render.resolution_y=round(width*9/16)
s.view_settings.exposure=.26
s.cycles.sample_clamp_direct=55.
s.render.image_settings.quality=100
camera(lambda t:((-841,-708,277),(-114.,118.+t*71.,-25.),51.-18.*t,-16.+9.*t))
