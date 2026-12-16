import numpy as np, math,cv2,os
from PIL import Image,ImageFont,ImageDraw,ImageFilter
from scipy.interpolate import splprep,splev
cv2.setNumThreads(1)
os.makedirs('fx',exist_ok=True); rng=np.random.default_rng(128)
def save(name,im):
 arr=np.array(im).astype('uint8')
 rgb=arr[:,:,:3].astype('f')
 yuv=cv2.transform(rgb,np.array([[.183,.614,.062,16], [-.1006,-.339,.439,128],[.4392,-.3989,-.0403,128]],'f'))
 with open('fx/'+name,'wb') as f:
  np.array([arr.shape[1],arr.shape[0]],'<i4').tofile(f)
  np.dstack([np.clip(yuv,0,255).astype('uint8'),arr[:,:,3]]).tofile(f)
def noise(w,h,sz):
 return cv2.resize(rng.standard_normal((max(2,round(h/sz)),max(2,round(w/sz)))).astype('f'),(w,h),interpolation=cv2.INTER_CUBIC)
def spline(pts,close=0,n=100):
 sp,u=splprep(np.array(pts).T,k=min(3,len(pts)-1),s=0,per=close);return list(zip(*splev(np.linspace(0,1,n),sp)))
def shape(d,pts,fill,outline=None,w=1):
 p=spline(pts+[pts[0]],1); d.polygon(p,fill); 
 if outline:d.line(p,outline,w)
def line(d,pts,color,width):
 d.line(spline(pts),color,width)
def ellipse(d,x,y,w,h,co):d.ellipse((x-w,y-h,x+w,y+h),co)
import os,functools
@functools.lru_cache(None)
def font(sz,family="Serif",weight="Regular"):
 path=os.path.join(os.environ.get("CJK_PATH","/usr/share/fonts/opentype/noto"),"Noto%sCJK-%s.ttc"%(family,weight))
 return ImageFont.truetype(path,sz,index=2)
def printcenter(d,x,y,s,f,color,gap=0):
 length=f.getlength(s)+gap*(len(s)-1)
 x-=length/2
 for ch in s:
  d.text((x,y),ch,font=f,anchor='lm',fill=color)
  x+=f.getlength(ch)+gap
def fadeblur(p,n):
 return p.convert('RGBa').filter(ImageFilter.GaussianBlur(n)).convert('RGBA')
for n,text in enumerate(["爱","错","爱的代价","他们曾经一无所有，","却拥有彼此。","后来，他们拥有了一切，","却开始计算，彼此应该拥有多少。"]):
 big=n<2; f=font(460 if big else 75 if n==2 else 103,"Serif")
 gap=0 if big else (42 if n==2 else 14)
 w=int(f.getlength(text)+gap*(len(text)-1))+80;h=610 if big else 180
 im=Image.new("RGBA",(w,h));d=ImageDraw.Draw(im)
 printcenter(d,w/2,h/2-15 if big else h/2-5,text,f,"#f4efe3" if n!=2 else "#e2d0b6",gap)
 save("type"+str(n),im)
# Original property schedule prop with its own letterpress and paper fibres.
def document(kind):
 w,h=740,1040
 im=Image.new('RGBA',(w,h),'#e3e6e4');d=ImageDraw.Draw(im)
 C='#232933';red='#96262c'
 printcenter(d,w/2,118,['财产分割清单','离婚协议书','房屋价值评估表'][kind],font(57,'Serif','Bold'),C,9)
 d.line((64,183,676,183),C,3)
 d.line((64,189,676,189),C,1)
 if kind!=1:
  data=[['项目','数量','甲方','乙方'],['房屋','壹套','50 %','50 %'],['车位','贰处','壹处','壹处'],['存款','合计','50 %','50 %'],['首饰','壹批','另议','另议'],['家具','壹批','另议','另议'],['其他','—','—','—']] if kind==0 else [['项目','面积','单价','估值'],['住宅','182 ㎡','—','待核'],['储藏室','15 ㎡','—','待核'],['车库','45 ㎡','—','待核'],['装修','—','—','待核'],['配套','—','—','待核'],['合计','242 ㎡','—','待核']]
  d.rectangle((65,250,675,320),'#afb4b4')
  for j in range(8):d.line((65,250+j*70,675,250+j*70),C,2)
  for j in range(5):d.line((65+j*152.5,250,65+j*152.5,740),C,2)
  for j,row in enumerate(data):
   for i,txt in enumerate(row):
    printcenter(d,141+i*152.5,282+j*70,txt,font(26,'Serif','Bold' if j==0 else 'Regular'),C,2)
 else:
  lines=['甲方　___________________','乙方　___________________','','双方经协商，就下列事项达成一致。','','一　双方自愿解除婚姻关系。','','二　共同财产的具体分割方式见附件。','','三　本协议一式两份，双方各执一份。']
  for j,txt in enumerate(lines):d.text((76,228+j*48),txt,font=font(30),fill=C)
 for j in range(2):d.text((70+320*j,859),['甲方','乙方'][j]+'　________',font=font(27),fill=C)
 printcenter(d,370,975,'—   1   —',font(17),C,2)
 if kind!=1:
  for i in (0,7):d.ellipse([486+i,722+i,649-i,885-i],outline=red,width=3)
  printcenter(d,568,799,'待核对',font(32,'Serif','Bold'),red,3)
 a=np.array(im).astype('f');y,x=np.mgrid[:h,:w]
 v=9*noise(w,h,1)+2*noise(w,h,4)+14*np.sin(x*.014+y*.003)-13*np.cos(x*.006+y*.005)+6*np.sin(y*.011)
 a[:,:,:3]+=v[:,:,None]
 return Image.fromarray(a.clip(0,255).astype('uint8'))
for i in range(3):save('doc%d'%i,document(i))
# White rose petal with a curled edge.
im=Image.new('RGBA',(256,260));d=ImageDraw.Draw(im)
shape(d,[(16,110),(33,50),(105,13),(138,29),(189,20),(235,54),(240,123),(204,181),(142,240),(119,232),(65,196)],'white')
a=np.array(im).astype('f');y,x=np.mgrid[:260,:256]
v=np.clip(.42+.13*np.sin(.03*x+.007*y)+.28*np.cos(y*.022+np.sin(x*.028))-y*.002+noise(256,260,6)*.05,-.42,.72)
a[:,:,:3]=np.array([238,225,206])+v[:,:,None]*np.array([51,59,72])
im=Image.fromarray(a.clip(0,255).astype('uint8'));save('petal',im);save('petalsoft',fadeblur(im,8))
# A London plane leaf. Veins fan out from the petiole and fine ridges catch the rim light.
sz=640
im=Image.new('RGBA',(sz,sz));d=ImageDraw.Draw(im)
pts=np.array([(314,533),(278,519),(191,547),(209,521),(116,539),(155,501),(29,457),(98,433),(35,363),(125,378),(107,355),(213,394),(160,322),(38,208),(103,215),(65,176),(120,197),(80,87),(197,186),(212,164),(255,278),(272,119),(294,151),(345,9),(357,103),(380,79),(363,200),(400,177),(378,279),(432,219),(461,220),(555,117),(540,212),(595,190),(563,228),(620,211),(494,349),(422,391),(510,373),(497,392),(606,376),(560,433),(622,445),(496,503),(536,522),(419,511),(432,539),(357,501)])
d.polygon(list(map(tuple,pts)),'white')
line(d,[(315,483),(306,547),(300,588),(317,629)],'white',10)
a=np.array(im).astype('f');y,x=np.mgrid[:sz,:sz];v=noise(sz,sz,4)*9+noise(sz,sz,28)*18+noise(sz,sz,1)*7+np.sin(np.arctan2(x-315,494-y)*10)*18-(y-350)*.14
a[:,:,:3]=np.array([152,69,19])+v[:,:,None]*np.array([1,.84,.36])
im=Image.fromarray(a.clip(0,255).astype('uint8'));d=ImageDraw.Draw(im)
for ex,ey in [(.09,.72),(.16,.18),(.534,.044),(.848,.21),(.9,.7)]:
 v=np.array([ex*sz-315,ey*sz-497]);o=np.array([315,494])
 d.line([tuple(o),tuple(o+v)],'#e1a457',4)
 for i in range(2,9):
  p=o+v*i/10
  for j in (-1,1):d.line([tuple(p),tuple(p+.11*v+.13*j*np.array([v[1],-v[0]]))],'#bc7731',1)
save("leaf",im);save('lsoft',fadeblur(im,11))
