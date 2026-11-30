from pathlib import Path
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
import numpy as np
from matplotlib.patches import FancyBboxPatch, Circle
root=Path(__file__).resolve().parents[1]/'reference_diagrams'
root.mkdir(parents=True, exist_ok=True)
blue='#163b61'; teal='#167c80'; navy='#18334f'; muted='#58697a'; grid='#dfe6ee'
plt.rcParams.update({'font.family':'DejaVu Sans','font.size':10,'svg.fonttype':'none'})

def wire(name,title,left,right,connections,notes):
    fig,ax=plt.subplots(figsize=(11.2,3.7),dpi=180);fig.patch.set_facecolor('white');ax.set_xlim(0,12);ax.set_ylim(0,6);ax.axis('off')
    ax.text(.2,5.72,title,fontsize=16,weight='bold',color=navy,va='center')
    ax.text(.2,5.25,'REFERENCE WIRING  /  Signal-level schematic, not a Proteus capture',fontsize=9,color=muted)
    n=len(connections); top=4.55; bottom=1.45; ys=np.linspace(top,bottom,n)
    for x,w,head in [(.25,3.1,left),(8.65,3.1,right)]:
        ax.add_patch(FancyBboxPatch((x,1.1),w,3.9,boxstyle='round,pad=.07,rounding_size=.1',facecolor='#f2f7fb',edgecolor=blue,linewidth=1.6))
        ax.text(x+w/2,4.83,head,ha='center',va='center',fontsize=11,weight='bold',color=navy)
    for y,(a,b,lab,d) in zip(ys,connections):
        ax.text(3.22,y,a,ha='right',va='center',fontsize=9.1,color=navy);ax.text(8.78,y,b,ha='left',va='center',fontsize=9.1,color=navy)
        col=teal if lab!='GND' else muted
        ax.plot([3.35,8.65],[y,y],color=col,lw=1.6)
        if d=='r':ax.annotate('',xy=(8.62,y),xytext=(8.05,y),arrowprops={'arrowstyle':'-|>','color':col,'lw':1.6})
        if d=='l':ax.annotate('',xy=(3.38,y),xytext=(3.95,y),arrowprops={'arrowstyle':'-|>','color':col,'lw':1.6})
        ax.text(6,y+.11,lab,ha='center',va='bottom',fontsize=8.5,color=col,bbox=dict(facecolor='white',edgecolor='none',pad=1))
    ax.text(.28,.73,notes[0],fontsize=9,color=navy);ax.text(.28,.31,notes[1],fontsize=8.5,color=muted)
    for ext in ['png','svg']:fig.savefig(root/f'{name}.{ext}',bbox_inches='tight',pad_inches=.15,dpi=180)
    plt.close(fig)
wire('A_UART_wiring','A  /  USART1 + virtual terminal','STM32F446RE','Virtual terminal',[
 ('PA9 / TX','RXD','115200 baud, 8N1','r'),('PA10 / RX','TXD','command input','l'),('GND','GND*','GND','')],
 ['PA5 -> 330 ohm resistor -> LED anode; LED cathode -> GND. Nucleo LD2 may be used instead.','*Common ground when using a physical USB-TTL adapter. Proteus virtual terminal may have no ground pin.'])
wire('B_SPI_wiring','B  /  SPI1 + W25Q32JV','STM32F446RE','W25Q32JV (SOIC-8)',[
 ('PA4 / CS','1 / CS#','active low','r'),('PA6 / MISO','2 / DO (IO1)','read data','l'),('PA7 / MOSI','5 / DI (IO0)','command / data','r'),('PA5 / SCK','6 / CLK','4 MHz, mode 0','r'),('3.3 V','8 / VCC','3.3 V',''),('GND','4 / GND','GND','')],
 ['Pins 3 / WP# and 7 / HOLD# -> 3.3 V; add 100 nF VCC-GND and 10 k pull-up on CS#.','Add terminal on PA9 TX -> RXD and PA10 RX <- TXD for 115200 8N1 log output.'])
wire('C_I2C_wiring','C  /  I2C1 + 16x2 LCD','STM32F446RE','PCF8574 LCD backpack',[
 ('PB6 / SCL','SCL','100 kHz, open-drain',''),('PB7 / SDA','SDA','7-bit address 0x27',''),('3.3 V*','VCC*','compatible supply',''),('GND','GND','GND','')],
 ['Fit one 4.7 k pull-up from each SCL and SDA to 3.3 V (unless module already has them).','*Use a verified 3.3 V module or a 5 V module with a bidirectional level shifter and pull-ups on both sides.'])

# Ideal protocol traces. Scales explicitly label nominal bus timing, not measured data.
fig,axes=plt.subplots(3,1,figsize=(11.2,8.1),dpi=170,gridspec_kw={'height_ratios':[1,1.4,1.3]});fig.patch.set_facecolor('white')

def prep(ax,title,xlim,ylim):
 ax.set_title(title,loc='left',fontsize=13,weight='bold',color=navy,pad=11);ax.set_xlim(*xlim);ax.set_ylim(*ylim);ax.set_yticks([]);ax.set_xticks([]);ax.spines[:].set_visible(False)
def signal(ax,t,y,base,lab,col=teal):
 ax.step(t,np.array(y)*.55+base,where='post',lw=1.8,color=col);ax.text(t[0]-.35,base+.25,lab,ha='right',va='center',weight='bold',fontsize=9,color=navy)
# UART idle, start, 8 LSB, stop, idle
ax=axes[0]; prep(ax,'UART  /  ASCII S (0x53), 115200 baud, 8N1',(-1.7,12),(0,1.8))
vals=[1,0,1,1,0,0,1,0,1,0,1,1];t=list(range(13));signal(ax,t,vals+[1],.35,'TX')
for j,l in enumerate(['Idle','Start','1','1','0','0','1','0','1','0','Stop','Idle']):ax.text(j+.5,1.12,l,ha='center',fontsize=9,color=muted)
for j in range(1,12):ax.axvline(j,ymin=.15,ymax=.55,color=grid,lw=.75,ls='--')
ax.text(0,-.04,'Bit time = 8.68 us; 10-bit frame = 86.8 us. Data sent LSB first.',transform=ax.transAxes,fontsize=9,color=muted)
# SPI clock edges, bits set before rising edge
ax=axes[1]; prep(ax,'SPI  /  Write Enable (0x06), mode 0, 4 MHz',(-1.8,10.3),(-.1,3.45))
bit=[0,0,0,0,0,1,1,0]
signal(ax,[0,.5,8.5,9.5],[1,0,1,1],2.45,'CS#',blue)
t=[0,.5];v=[0,0]
for j in range(8):t.extend([j+.75,j+1.25]);v.extend([1,0])
t.append(9.5);v.append(0);signal(ax,t,v,1.38,'SCK')
signal(ax,[0,.5]+[j+.5 for j in range(1,8)]+[8.5,9.5],[0]+bit+[0,0],.3,'MOSI')
for j,b in enumerate(bit):ax.text(j+1,.99,str(b),ha='center',fontsize=8.5,color=muted)
ax.text(.02,-.04,'SCK idle low, sample on rising edge; 0.25 us/clock, 2 us per byte (excluding CS gaps).',transform=ax.transAxes,fontsize=9,color=muted)
# I2C start, 18 cycles and stop; address write and expander byte
ax=axes[2];prep(ax,'I2C  /  PCF8574 write: 0x4E, ACK, 0x38, ACK',(-2,20),(0,2.65))
bits=[int(c) for c in '01001110']+[0]+[int(c) for c in '00111000']+[0]
t=[0,.4,.7];v=[1,1,0]
for j in range(18):t.extend([j+1.0,j+1.55]);v.extend([1,0])
t.extend([19.0,19.6]);v.extend([1,1]);signal(ax,t,v,1.48,'SCL',blue)
t2=[0,.4];v2=[1,0]
for j,b in enumerate(bits):t2.append(j+.7);v2.append(b)
t2.extend([18.8,19.3,19.6]);v2.extend([0,1,1]);signal(ax,t2,v2,.33,'SDA')
for j,b in enumerate(bits):ax.text(j+1.12,1.1,'A' if j in [8,17] else str(b),ha='center',fontsize=8,color=muted)
ax.text(.4,2.25,'START',ha='left',fontsize=8.5,color=muted);ax.text(19.3,2.25,'STOP',ha='right',fontsize=8.5,color=muted)
ax.text(.02,-.04,'100 kHz -> 10 us/clock; A = slave ACK (SDA low on ninth pulse). 0x38 is first init nibble.',transform=ax.transAxes,fontsize=9,color=muted)
fig.subplots_adjust(hspace=.85,left=.08,right=.98,top=.93,bottom=.07)
for ext in ['png','svg']:fig.savefig(root/f'protocol_waveforms.{ext}',dpi=170,bbox_inches='tight',pad_inches=.2)
plt.close(fig)
