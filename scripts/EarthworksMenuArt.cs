// Original drawings in a 96-unit coordinate system. No game assets are inputs.
using System;
using System.IO;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;

public sealed class EarthworksMenuArt
{
    const int Size = 96, Scale = 6;
    const string Ink = "39281B", Sepia = "663E21", White = "FFF5D7";
    Graphics g;

    static Color Paint(string hex) {
        return Color.FromArgb(unchecked((int)(Convert.ToUInt32(hex,16) |
            (hex.Length == 6 ? 0xFF000000u : 0u))));
    }
    static PointF[] Points(float[] coords) {
        var p = new PointF[coords.Length/2];
        for (int i=0; i<p.Length; ++i) p[i] = new PointF(coords[i*2],coords[i*2+1]);
        return p;
    }
    static Pen Stroke(string color,float width) {
        var p = new Pen(Paint(color),width);
        p.LineJoin = LineJoin.Round;
        p.StartCap = p.EndCap = LineCap.Round;
        return p;
    }
    void Line(string color,float width,params float[] coords) {
        using (var p=Stroke(color,width)) g.DrawLines(p,Points(coords));
    }
    void Shape(string fill,string edge,float width,params float[] coords) {
        using (var path=new GraphicsPath()) {
            path.AddPolygon(Points(coords));
            Draw(path,fill,edge,width);
        }
    }
    void Disc(float x,float y,float radius,string fill,string edge=null,float width=0) {
        using (var path=new GraphicsPath()) {
            path.AddEllipse(x-radius,y-radius,2*radius,2*radius);
            Draw(path,fill,edge,width);
        }
    }
    // A pair of colors gives a vertical wash. Prefix with '>' for horizontal.
    void Draw(GraphicsPath path,string fill,string edge,float width) {
        if (fill!=null) {
            var colors=fill.TrimStart('>').Split('/');
            if (colors.Length==1) {
                using(var brush=new SolidBrush(Paint(fill))) g.FillPath(brush,path);
            } else {
                var bounds=path.GetBounds();
                bounds.Inflate(0.1f,0.1f);
                using(var brush=new LinearGradientBrush(bounds,Paint(colors[0]),Paint(colors[1]),
                    fill[0]=='>' ? 0f : 90f)) g.FillPath(brush,path);
            }
        }
        if (edge!=null) using(var pen=Stroke(edge,width)) g.DrawPath(pen,path);
    }
    static int Channel(double c) { return Math.Min(255,Math.Max(0,(int)Math.Round(c))); }

    // Faded ochre around all four edges, with a warmer, irregular inner rim.
    // Work at output resolution so that the paper grain stays at one pixel.
    static Bitmap Paper() {
        var paper=new Bitmap(Size,Size,PixelFormat.Format32bppArgb);
        var random=new Random(731);
        var stops=new [] { "80553E","AD7660","D39377","F1BC8B","FADCAA","FFEBC4" };
        var tones=Array.ConvertAll(stops,Paint);
        for (int y=4;y<91;++y) for (int x=4;x<92;++x) {
            double u=Math.Min(x-10.0,86.0-x)+0.22*Math.Sin(y*0.49)+0.19*Math.Sin(y*2.83);
            double v=Math.Min(y-9.0,84.0-y)+0.19*Math.Cos(x*0.3)+0.17*Math.Cos(x*1.7);
            double fringe=random.NextDouble()-0.5;
            double distance=Math.Min(u,v);
            double alpha=Math.Max(0,Math.Min(1,0.84+distance+fringe*0.63));
            if (distance<0) alpha=Math.Max(alpha,0.12*Math.Exp(distance*1.5)*(fringe+0.65));
            if (alpha<0.014) continue;
            double stain=0.12*Math.Sin(x*0.36+y*0.31)+0.12*Math.Cos(x*0.24-y*0.11);
            double fade=5.24*(1-Math.Exp(-Math.Max(0,distance+0.05+stain+fringe*0.41)/3.55));
            fade-=1.4*Math.Exp(-Math.Max(0,Math.Max(u,v))/5.5);
            fade=Math.Min(4.999,Math.Max(0,fade));
            int i=(int)fade;
            double t=fade-i;
            Color a=tones[i],b=tones[i+1];
            double grain=(random.NextDouble()+random.NextDouble()-1)*(4+17*Math.Exp(-Math.Max(0,distance)/2));
            if (random.NextDouble()<0.019) grain-=random.NextDouble()*18;
            paper.SetPixel(x,y,Color.FromArgb(Channel(alpha*255),Channel(a.R+(b.R-a.R)*t+grain),
                Channel(a.G+(b.G-a.G)*t+grain),Channel(a.B+(b.B-a.B)*t+grain)));
        }
        return paper;
    }

    void Hatch(float step,params float[] coords) {
        var state=g.Save();
        using (var path=new GraphicsPath()) {
            path.AddPolygon(Points(coords));
            g.SetClip(path);
            for(float x=-90;x<95;x+=step) Line("AC5F351B",1.17f,x,90,x+90,0);
        }
        g.Restore(state);
    }

    void Projects() {
        // Section through a bank. Leave a cut below the bucket and a level bench for the tracks.
        Hatch(5,15,66,23,66,28,71,35,71,43,60,81,60,81,79,15,79);
        Line(Sepia,2.1f,15,66,23,66,28,71,35,71,43,60,81,60);
        Line("51321E",2,41,59,80,59);

        // Crawler frame and shoes.
        Line("36291D",10,45,54,74,54);
        Line("857666",7.5f,45,54,74,54);
        Line("241F1A",5.2f,45,54,74,54);
        for(int i=0;i<6;i++) {
            float x=45+i*5.8f;
            Disc(x,54,2.2f,"AB9780/4E4236","241F1A",0.6f);
            Disc(x,54,0.9f,"2B221D");
        }
        for(int i=45;i<=74;i+=4) Line("372C24",1,i,57,i+1,59);
        Shape("524330",Ink,1,49,46,71,46,68,50,51,50);

        // Engine housing and counterweight.
        Shape("FFD048/D4850A",Ink,1.65f,39,41,57,38,77,38,80,41,80,47,77,48,40,48);
        Shape("41372D",null,0,61,40,79,40,79,43,61,43);
        Line("FFDC68",1.2f,63,39.3f,76,39.3f);
        Line("493524",2.4f,71,37,71,32,73,31);
        for(int i=65;i<71;i+=2) Line("5F3C1F",0.9f,i,44,i,46);
        // Slanted cab. Thin highlights on the glass and the leading pillar.
        Shape("F1AE21/BC700C",Ink,1.7f,44,43,47,27,51,25,61,25,63,42,61,46,46,46);
        Shape("96C5CB/263B42","201F1D",1.3f,47,39,49,28,59,28,60,39);
        Line("FFEDAE",1,48,28,46,39);
        Line("E2F8EC",1,50,29,55,29,49,34);
        Line("211D17",1.7f,54,28,54,40);
        Line("3D3025",2,47,25,62,25);
        Line("604023",1,56,41,59,41);

        // Two articulated arms, with separate ram, piston and pivot pins.
        Line("3B3024",2.5f,43,35,31,16,19,23);
        Line("E5DDD0",1.1f,41,33,30.5f,17,20,23);
        Shape("FFCF39/D88008",Ink,1.65f,47,44,42,47,31,27,26,22,28,18,37,23);
        Shape("FFCE38/E6940D",Ink,1.65f,33,22,28,25,21,50,16,50,21,27,25,19,29,18);
        Line("FFE886",1.2f,20,40,23,28,27,21,30,21);
        Line("FFE383",1.1f,32,24,35,26,43,42);
        Line(Ink,2.2f,39,44,32,33,28,27);
        Line("C1B8A0",1,38,43,32,33);
        Line("433428",2.1f,19,27,15,46,18,51);
        Line("EBD9A9",0.95f,17,36,15,46);
        Shape("5A5041/251F19",Ink,1.4f,17,48,22,49,24,55,33,58,27,62,18,60,15,56);
        Shape("F4B120/B36A11",Ink,1,17,49,21,50,22,55,27,59,19,57);
        Line("2A2119",1.5f,29,59,33,61);
        foreach (var joint in new[]{new PointF(28,21),new PointF(19,50),new PointF(44,44)}) {
            Disc(joint.X,joint.Y,1.9f,"463323",Ink,0.7f);
            Disc(joint.X-0.2f,joint.Y-0.2f,0.85f,"E6C780");
        }
    }
    // A survey rod with alternating bands and a small metal cap.
    void Rod(float x,float y,float height) {
        Line("6D462C",1.3f,x-3,y+1,x+4,y-1);
        Line(Ink,5.1f,x,y-1,x,y-height);
        for (int i=0;i<4;i++) {
            float top=y-height+height*i/4;
            Shape(i%2==0?">FF5B39/9E190E":">FFFFF5/D6C5A2",null,0,
                x-1.6f,top,x+1.6f,top,x+1.6f,top+height/4,x-1.6f,top+height/4);
        }
        Line("322923",1.45f,x-1.9f,y-height,x+1.9f,y-height);
        Line("FFF3CD",0.7f,x-1,y-height+1,x-1,y-2);
    }
    void NewSite() {
        // Survey plot with a hatched vertical cut and a pegged boundary.
        Shape("F9D798/C4854E",Sepia,1.3f,15,48,44,32,79,44,79,56,48,76,15,61);
        Hatch(5,15,48,48,62,79,44,79,56,48,76,15,61);
        Line(Sepia,1.5f,48,62,48,76);
        Shape("F8DA94/F3B74F",Sepia,1.9f,15,48,44,30,79,43,48,62);
        // Survey grid follows the perspective of the top face.
        for(int i=1;i<=3;i++) {
            float f=i/4f;
            Line("98542E14",1.1f,15+29*f,48-18*f,48+31*f,62-19*f);
            Line("98542E14",1.1f,15+33*f,48+14*f,44+35*f,30+13*f);
        }
        Rod(44,34,18);
        Rod(73,44,16);
        Line("58391E",1.6f,20,43,44,29,73,39,48,53,20,43);
        Line("FFF0AA",0.85f,20,42,44,28,73,38,48,52,20,42);
        Rod(20,49,21);
        Rod(47,59,20);

        // Raised green action badge, separate from the small window light.
        Disc(69.7f,70.1f,19.1f,"58302413");
        Disc(69,68,18.6f,"71B744/124D0B","344414",1.2f);
        Disc(69,67.5f,16.9f,"57BB19/087900","A7D45B",0.65f);
        Line("226305",7.5f,59,69,79,69);
        Line("226305",7.5f,69,59,69,79);
        Shape("FFFDE9/FFECC0",null,0,57,64,81,64,81,71,57,71);
        Shape("FFFDE9/FFECC0",null,0,65.5f,55.5f,72.5f,55.5f,72.5f,79.5f,65.5f,79.5f);
    }

    void Blueprints() {
        // A stack of plans, with a folded corner and a curled drawing on top.
        var state=g.Save();
        g.TranslateTransform(48,47);
        g.RotateTransform(-10);
        g.TranslateTransform(-48,-47);
        Shape("5B3D2415",null,0,20,28,78,28,78,79,20,79);
        Shape("FFF8DC/C0A47A","644226",1.4f,20,27,76,27,76,76,20,76);
        Shape("FFFCE3/EAD4A9","725237",1.2f,19,24,75,24,75,72,19,72);
        Shape("3B83A3/164567","273039",1.5f,21,20,74,20,74,68,21,68);
        Line("BCD9D8",0.85f,27,22,72,22,72,66,27,66);
        for(int x=33;x<72;x+=6) Line("588ACEDE",0.65f,x,23,x,65);
        for(int y=26;y<66;y+=6) Line("588ACEDE",0.65f,30,y,71,y);
        // Stepped footprint, partition walls and dimension lines.
        Line("FFF9DC",2.7f,35,53,35,32,54,32,54,39,65,39,65,57,35,57,35,53);
        Line("F7FAE6",1.65f,35,45,43,45,43,38);
        Line("F7FAE6",1.65f,55,57,55,49,65,49);
        Line("F7FAE6",1.65f,54,39,49,39);
        Line("FFFBDA",1,35,26,35,30,35,28,54,28,54,26,54,30);
        Line("FFFBDA",1,35,60,35,64,35,62,65,62,65,60,65,64);
        Line("FFFBDA",1,67,39,70,39,68.5f,39,68.5f,57,67,57,70,57);
        // The highlight sits on the ridge of the paper roll.
        Shape("7927160F",null,0,23,21,34,21,34,67,23,67);
        using (var roll=new GraphicsPath()) {
            roll.AddBezier(16,23,16,16,30,16,30,23);
            roll.AddLine(30,23,30,69);
            roll.AddLine(30,69,16,69);
            roll.CloseFigure();
            Draw(roll,">FFFAE3/B99E76",Ink,1.35f);
        }
        Line("FFFCED",2.8f,20,21,20,67);
        Line("AD9060",1,28,22,28,66);
        using (var rim=new GraphicsPath()) {
            rim.AddEllipse(16,64,14,10);
            Draw(rim,"E6C796/FFF9DE",Ink,1.25f);
        }
        using (var core=new GraphicsPath()) {
            core.AddEllipse(19,66,8.5f,5.5f);
            Draw(core,"60492D/B39971","846137",0.8f);
        }
        Line("FFF5DA",1.25f,22,71,26,70,25,69);
        g.Restore(state);
    }

    void OpenLight() {
        Disc(80,16,10.6f,"4A3626","37281D",1.1f);
        Disc(80,16,9.3f,"FFFCE6/E1C497");
        Disc(80,16,7.5f,"0E813C/21DC59","1B5521",0.85f);
        Disc(78.1f,13.3f,2,"B4EEFFD8");
    }

    void MakeIcon(string folder,Bitmap paper,string name,Action artwork) {
        using(var large=new Bitmap(Size*Scale,Size*Scale,PixelFormat.Format32bppArgb))
        using(g=Graphics.FromImage(large)) {
            g.SmoothingMode=SmoothingMode.AntiAlias;
            g.ScaleTransform(Scale,Scale);
            artwork();
            foreach(bool open in new[]{false,true}) {
                if(open) OpenLight();
                using(var output=(Bitmap)paper.Clone()) {
                    using(var dest=Graphics.FromImage(output)) {
                        dest.InterpolationMode=InterpolationMode.HighQualityBicubic;
                        dest.PixelOffsetMode=PixelOffsetMode.HighQuality;
                        dest.DrawImage(large,0,0,Size,Size);
                    }
                    output.Save(Path.Combine(folder,name+(open?"_open":"")+".png"),ImageFormat.Png);
                }
            }
        }
    }

    public void Generate(string folder) {
        Directory.CreateDirectory(folder);
        using(var paper=Paper()) {
            MakeIcon(folder,paper,"earthworks_planning",Projects);
            MakeIcon(folder,paper,"earthworks_new_site",NewSite);
            MakeIcon(folder,paper,"earthworks_blueprints",Blueprints);
        }
    }
}
