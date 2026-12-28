"""Original flight log. Each chapter has a 1-based local frame counter at the selected acquisition rate."""
cuts=[
    ('limb',15,'Departure'),('wake',15,'Departure'),('keel',12,'Departure'),
    ('helm',10,'Deck'),('crossing',13,'Deck'),('vault',14,'Deck'),('glass',8,'Deck'),
    ('nova',7,'Nova'),('flash',3,'Deck'),('failure',10,'Deck'),('stream',12,'Strike'),
    ('puncture',10,'Strike'),('orbit',10,'Strike'),('fall',12,'Ice'),
    ('plough',10,'Ice'),('hush',11,'Ice'),('pulse',8,'Deck')]
length={k:n for k,n,_ in cuts};module={k:m for k,n,m in cuts}
assert sum(length.values())==180
# PRISM. Keep the 0.0.6 negative usable independently, including its original numbering.
prism_takes=[("foundry",12,"Foundry"),("weld",9,"Foundry"),("burn",9,"Foundry"),("cryo",11,"Berth"),("officers",3,"Officers"),("cathedral",8,"Prism"),("rupture",6,"Prism")]
for k,n,m in prism_takes:length[k]=n;module[k]=m
length["marquee"]=4;module["marquee"]="Marquee"
# Second pass. No pickup overwrites a previously approved negative.
pickups=[("join",4,"Foundry"),("bootstrap",6,"ColdBoot"),("genesis",7,"FirstLight"),("post",5,"ColdBoot"),("stasis",11,"LastWatch"),
         ("shield",7,"Departure"),("interrupt",15,"ColdBoot"),("sentience",8,"Prism"),
         ("disconnect",6,"Prism"),("graze",12,"Scar"),("corehit",10,"Scar"),
         ("coast",10,"Scar"),("bowshock",12,"Ice"),("strikeice",10,"Ice")]
for k,n,m in pickups:length[k]=n;module[k]=m
