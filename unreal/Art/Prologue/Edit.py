"""Original flight log. Each chapter has a 1-based local frame counter at 24 fps."""
cuts=[
    ('limb',15,'Departure'),('wake',15,'Departure'),('keel',12,'Departure'),
    ('helm',10,'Deck'),('crossing',13,'Deck'),('vault',14,'Deck'),('glass',9,'Deck'),
    ('flash',9,'Deck'),('failure',10,'Deck'),('stream',12,'Strike'),
    ('puncture',10,'Strike'),('orbit',10,'Strike'),('fall',12,'Ice'),
    ('plough',10,'Ice'),('hush',11,'Ice'),('pulse',8,'Deck')]
length={k:n for k,n,_ in cuts};module={k:m for k,n,m in cuts}
assert sum(length.values())==180
