#requires -Version 7.0
# Offline quality gate for the creature or first-person bake. No graphics device.
param([string]$Target='Build\ArtSource',[switch]$Gear)
if ($Gear -and !$PSBoundParameters.ContainsKey('Target')) { $Target='Saved\Checks\GearSource' }
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$source=Join-Path $root $Target
$evidence=Join-Path $root ($Gear ? 'Saved\Checks\GearSamples' : 'Saved\Checks\Hide')
New-Item -ItemType Directory -Path $evidence -Force | Out-Null
if (-not ('HideProof' -as [type])) {
    Add-Type -CompilerOptions '/optimize' -TypeDefinition @'
using System;
using System.IO;
public static class HideProof {
    const int N=4096, stride=4*N;
    static byte[] Read(string name) {
        byte[] a=File.ReadAllBytes(name);
        if(a.Length!=N*stride+18 || a[2]!=2 || BitConverter.ToUInt16(a,12)!=N ||
            BitConverter.ToUInt16(a,14)!=N || a[16]!=32 || a[17]!=40)
            throw new InvalidDataException("Invalid 4K TGA: "+name);
        return a;
    }
    static int Delta(byte[] a,int i,int j) {
        int x=a[i]-a[j], y=a[i+1]-a[j+1], z=a[i+2]-a[j+2], w=a[i+3]-a[j+3];
        return x*x+y*y+z*z+w*w;
    }
    // Compare wrap transitions to native texel gradients along both axes.
    // Exact edge equality would duplicate a texel and hide a bad derivative.
    static double Edge(byte[] a, int step, int pitch) {
        double seam=0, body=0;
        for(int i=18;i<18+N*pitch;i+=pitch) {
            seam+=Delta(a,i,i+(N-1)*step);
            for(int j=i+step;j<i+N*step;j+=step*11) body+=Delta(a,j,j-step);
        }
        double ratio=Math.Sqrt(seam*Math.Ceiling((N-1)/11.0)/Math.Max(body,1));
        if(ratio<.1) throw new InvalidDataException("Duplicated wrap texels");
        return ratio;
    }
    public static string Verify(string path, out byte[] panel) {
        byte[] c=Read(path+"_CR.tga"), n=Read(path+"_N.tga");
        double sum=0, energy=0, rough=0, scatter=0, native=0, normal=0;
        int count=N*N;
        for(int i=18;i<n.Length;i+=4) {
            int x=2*n[i+2]-255, y=2*n[i+1]-255, z=2*n[i]-255;
            if(z<=0 || Math.Abs(x*x+y*y+z*z-65025)>900 || n[i+3]!=255)
                throw new InvalidDataException("Invalid tangent normal in "+path);
            normal+=x*x+y*y;
            double luma=.2126*c[i+2]+.7152*c[i+1]+.0722*c[i];
            sum+=luma; energy+=luma*luma; rough+=c[i+3]; scatter+=c[i+3]*c[i+3];
            if((i-18)%stride>0) native+=Delta(c,i,i-4);
        }
        double cEdge=Math.Max(Edge(c,4,stride),Edge(c,stride,4));
        double nEdge=Math.Max(Edge(n,4,stride),Edge(n,stride,4));
        double lumaSD=Math.Sqrt(energy/count-Math.Pow(sum/count,2));
        double roughSD=Math.Sqrt(scatter/count-Math.Pow(rough/count,2));
        double bump=Math.Sqrt(normal/count)/255;
        double delta=Math.Sqrt(native/count/4);
        string result=String.Format(System.Globalization.CultureInfo.InvariantCulture,
            "{0} luma {1:F2}+/-{2:F2} roughness {3:F3}+/-{4:F3} XY RMS {5:F3} adjacent {6:F2} edge/body CR {7:F2} N {8:F2}",
            Path.GetFileName(path),sum/count,lumaSD,rough/count/255,roughSD/255,bump,delta,cEdge,nEdge);
        double alpha=rough/count/255;
        bool leather=path.EndsWith("Saddle"), steel=path.EndsWith("Flint");
        double binder=leather ? .59 : steel ? .414 : path.EndsWith("Husk") ? .71 : path.EndsWith("Brine") ? .48 : .65;
        if(cEdge>1.75 || nEdge>1.75 || lumaSD<9 || roughSD<5 || Math.Abs(alpha-binder)>.1 ||
            bump<.028 || bump>.35 || delta<.6 || delta>16)
            throw new InvalidDataException("Detail, wrap or amplitude out of range: "+result);
        if(steel || leather) {
            // Sample near both UV boundaries of the receiver, or at the
            // two glove welts. Compare each region with the whole finish.
            double pigment=0, finish=0;
            for(int y=0;y<N;y+=4) for(int x=0;x<32;x++) {
                int k=18+y*stride+4*(leather ? 962+x : x);
                int j=18+y*stride+4*(leather ? N-963-x : N-1-x);
                pigment+=c[k+1]+c[j+1];finish+=c[k+3]+c[j+3];
            }
            pigment/=N*16.0;
            finish/=N*16.0*255.0;
            result+=String.Format(System.Globalization.CultureInfo.InvariantCulture,
                " {0} G {1:F2} roughness {2:F3}",leather ? "seams":"edges",pigment,finish);
            if(steel && (pigment<sum/count+9 || finish>alpha-.04) ||
               leather && pigment>sum/count-9)
               throw new InvalidDataException("Missing polish or welt: "+result);
        }
        byte[] tint=leather ? new byte[]{130,73,52} : steel ? new byte[]{48,62,72} :
             path.EndsWith("Husk") ? new byte[]{209,180,136} :
             path.EndsWith("Brine") ? new byte[]{152,153,104} : new byte[]{135,65,60};
        panel=Proof(c,n,tint,leather ? 812 : steel ? 0 : 1792,leather ? 1380 : steel ? 360 : 1792);
        return result;
    }
    // Contact sheet drawn from the bake, not a game capture. Left is the
    // pigment across the UV wrap. Middle and right use a warm grazing light
    // and the principal sculpt tint, with a one-texel-per-pixel crop at right.
    static byte[] Proof(byte[] c,byte[] n,byte[] tint,int cutX,int cutY) {
        byte[] output=new byte[1536*512*4];
        double[] baseColor=Array.ConvertAll(tint,b=>(double)Linear(b/255.0));
        double gray=.3*baseColor[0]+.59*baseColor[1]+.11*baseColor[2];
        for(int k=0;k<3;k++)baseColor[k]+=.104*(gray-baseColor[k]);
        for(int part=0;part<3;part++) for(int y=0;y<512;y++) for(int x=0;x<512;x++) {
            int size=part==2 ? 1:8;
            int u=part==2 ? cutX+x : (size*x+(part==0 ? 2048 : 0))%N;
            int v=part==2 ? cutY+y : (size*y+(part==0 ? 2048 : 0))%N;
            int index=18+u*4+v*stride, dest=((part*512+x)+1536*y)*4;
            double red=0,green=0,blue=0,nx=0,ny=0,nz=0,rough=0;
            for(int j=0;j<size;j++) for(int i=0;i<size;i++) {
                int k=index+stride*j+i*4;
                red+=c[k+2];green+=c[k+1];blue+=c[k];rough+=c[k+3];
                nx+=n[k+2];ny+=n[k+1];nz+=n[k];
            }
            double q=1.0/(255*size*size);
            red*=q;green*=q;blue*=q;rough*=q;
            nx=nx*2*q-1;ny=ny*2*q-1;nz=nz*2*q-1;
            if(part!=0) {
                double key=Math.Clamp(nz*.53-.72*nx-.44*ny,0,1);
                double spec=.27*Math.Pow(Math.Max(0,key),4+10*rough)*(1-rough);
                double hue=Math.Clamp((Linear(green)*1.69-.41)/1.01,0,1);
                hue=hue*hue*(3-2*hue);
                red=Lit(red,baseColor[0],key,spec,.886+.199*hue);
                green=Lit(green,baseColor[1],key,spec,.947+.077*hue);
                blue=Lit(blue,baseColor[2],key,spec,1.065-.114*hue);
            }
            output[dest]=(byte)(255*blue+.5);
            output[dest+1]=(byte)(255*green+.5);
            output[dest+2]=(byte)(255*red+.5);
            output[dest+3]=255;
        }
        return output;
    }
    static double Linear(double c) {
        return c<.04045 ? c/12.92:Math.Pow((c+.055)/1.055,2.4);
    }
    static double Lit(double color,double dye,double key,double specular,double hue) {
        double grain=Math.Clamp(1.69*Linear(color),.19,1.72);
        return Math.Pow(Math.Min(1,dye*(.1+.9*grain*hue)*(.45+1.4*key)+specular),1/2.2);
    }
}
'@
}
$studies=$Gear ? @('Saddle','Flint') : @('Husk','Brine','Cinder')
foreach ($name in $studies) {
    [byte[]]$panel=$null
    [HideProof]::Verify((Join-Path $source "T_$name"),[ref]$panel)
    $format=[Drawing.Imaging.PixelFormat]::Format32bppArgb
    $bmp=[Drawing.Bitmap]::new(1536,512,$format)
    try {
        $area=[Drawing.Rectangle]::new(0,0,$bmp.Width,$bmp.Height)
        $data=$bmp.LockBits($area,[Drawing.Imaging.ImageLockMode]::WriteOnly,$format)
        try { [Runtime.InteropServices.Marshal]::Copy($panel,0,$data.Scan0,$panel.Length) }
        finally { $bmp.UnlockBits($data) }
        $bmp.Save((Join-Path $evidence "$name.png"),[Drawing.Imaging.ImageFormat]::Png)
    } finally { $bmp.Dispose() }
}
