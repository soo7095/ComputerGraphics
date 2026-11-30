"""Synthetic equirectangular daylight; no photograph. JPEG is display sRGB, HDR is linear."""
from pathlib import Path
import numpy as np
from PIL import Image
import cv2
out=Path(__file__).resolve().parents[1]/'assets/world'
w,h=2048,1024
lon,lat=np.meshgrid((np.arange(w)+.5)/w*2*np.pi,np.pi/2-(np.arange(h)+.5)/h*np.pi)
z=np.sin(lat);t=np.maximum(z,0)**.55
horizon=np.array([.69,.79,.90]);zenith=np.array([.115,.39,.78]);ground=np.array([.26,.30,.25]);sky=horizon+(zenith-horizon)*t[...,None]
x=np.cos(lat)*np.cos(lon);y=np.cos(lat)*np.sin(lon)
noise=.52*np.sin(13*x+8*y+11*z)+.29*np.sin(25*x-17*y+22*z)+.15*np.sin(47*x+32*y-25*z)+.09*np.cos(81*y+31*z)
cloud=np.clip((noise-.19)*2.1,0,1)*np.clip(z*6,0,1)*.80
sky=sky*(1-cloud[...,None])+np.array([.97,.98,1.])*cloud[...,None]
blend=np.clip(-z*8,0,1)[...,None];sky=sky*(1-blend)+ground*blend
rgb=np.where(sky<=.0031308,12.92*sky,1.055*np.power(sky,1/2.4)-.055)
Image.fromarray(np.uint8(np.clip(rgb,0,1)*255+.5)).save(out/'daylight_synthetic.jpg',quality=94,subsampling=0)
rad=cv2.resize((sky*1.1).astype(np.float32),(512,256),interpolation=cv2.INTER_AREA)
assert cv2.imwrite(str(out/'daylight_synthetic.hdr'),rad[:,:,::-1]);print('Synthetic sky 2048x1024 JPEG; linear HDR 512x256')
