#include "AstralMode.h"
#include "Engine/Engine.h"
#include "Engine/Canvas.h"
#include "GameFramework/Controller.h"

int AAstralWalker::FloorPlan() const
{
 const FVector At=GetActorLocation()*.01;
 if(At.X< -20.&&At.X> -68.&&At.Y< -19.72&&At.Y> -47.3&&At.Z>8.72)return 9;
 if(InsideWell(At))return 0;
 if(Downstairs||UnderTravel||At.Z< -3.)return 5;
 if(HouseInterior()>=0)return 9+HouseInterior();
 if(At.X< -87.7&&FVector::DistSquared2D(At,FVector(-104.,-44.,0.))<17.2*17.2)return 9;
 if(At.Z>35.||Moving)return 2;
 if(Region()==0&&At.X< -67.)return 9;
 if(Region()==1&&At.X>77.)return 10;
 if(Region()==2&&(At.Y>76.||At.X< -63.))return 11;
 if(At.X>72&&At.Y>63)return 12;
 if(Region()>=0)return 3;
 if(Deck()>0&&Deck()<6)return 3+Deck();
 if(At.Z>10.96&&At.Y>=-6)return 1;
 if(At.Y>16.)return 3;
 return 0;
}

void AAstralHUD::DrawPlan(AAstralWalker* W)
{
 const FLinearColor Pane(.006f,.015f,.028f,.96f),Grid(.029f,.066f,.079f),Ink(.018f,.045f,.071f);
 const FLinearColor Gold(.91f,.635f,.273f),Pale(1.f,.922f,.745f),Ice(.38f,.874f,.795f),Sky(.17f,.44f,.52f);
 const FLinearColor Line(.409f,.327f,.181f),Room(.058f,.125f,.155f),Green(.034f,.145f,.132f),Oak(.177f,.094f,.056f);
 const double MidX=Canvas->SizeX*.5,MidY=Canvas->SizeY*.5;
 const double K=FMath::Min(MidX/731.,MidY/416.);
 auto Rect=[&](double X,double Y,double B,double H,FLinearColor Color){
  DrawRect(Color,MidX+K*X,MidY+K*Y,K*B,K*H);
 };
 auto Stroke=[&](FVector2D A,FVector2D B,FLinearColor Color,double Size=1.4){
  DrawLine(MidX+A.X*K,MidY+A.Y*K,MidX+B.X*K,MidY+B.Y*K,Color,FMath::Max(1.,Size*K));
 };
 auto Text=[&](const FString& Content,double X,double Y,double Sc,FLinearColor Tint,bool Center=true){
  float SizeX=0,SizeY=0;
  auto Font=GEngine->GetMediumFont();
  GetTextSize(Content,SizeX,SizeY,Font,K*Sc);
  auto PosX=MidX+X*K-(Center?SizeX*.5:0.);
  auto PosY=MidY+Y*K-SizeY*.5;
  DrawText(Content,Pane,PosX+1,PosY+1,Font,K*Sc);
  DrawText(Content,Tint,PosX,PosY,Font,K*Sc);
 };
 auto Border=[&](double X,double Y,double B,double H,FLinearColor Color){
  Stroke({X,Y},{X+B,Y},Color);Stroke({X+B,Y},{X+B,Y+H},Color);
  Stroke({X+B,Y+H},{X,Y+H},Color);Stroke({X,Y+H},{X,Y},Color);
 };
 auto Circle=[&](FVector2D C,double R,FLinearColor Color,double Thick=1.1){
  for(int i=0;i<44;i++)Stroke(C+FVector2D(R,0).GetRotated(i*360./44.),C+FVector2D(R,0).GetRotated((i+1)*360./44.),Color,Thick);
 };
 auto Star=[&](FVector2D C,double R,FLinearColor Color){
  for(int i=0;i<8;i++)Stroke(C,C+FVector2D(i%2?R*.57:R,0.).GetRotated(i*45.),Color,1.84);
 };
 const int Page=W->AtlasPage;
 int Here=W->FloorPlan();
 const FVector Position=W->GetActorLocation()*.01;
 const bool OnMap=Here==Page||(Page==3&&(Here>=9||(Position.Y>5&&Here==0)));
 const TCHAR* Pages[]={TEXT("一层与北阶"),TEXT("二层馆藏"),TEXT("星辰天台"),TEXT("广场与四院"),TEXT("三层 · 议事与阶梯课堂"),TEXT("四层 · 档案核验"),TEXT("五层 · 植物标本"),TEXT("六层 · 光谱研究"),TEXT("七层 · 星空测绘"),TEXT("炽焰学院"),TEXT("符术学院"),TEXT("影时学院"),TEXT("灵愈学院")};
 Rect(-680,-368,1360,736,Pane);
 Border(-671,-359,1342,718,Line);
 Border(-664,-352,1328,704,Grid);
 for(int I:{-1,1})for(int J:{-1,1})Star({I*664.,J*352.},12,Gold);
 Text(TEXT("星 辉 魔 法 学 院     /     导 览"),-626,-303,1.60,Gold,false);
 Text(W->Area(),452,-303,1.28,Ice);
 const double Left=-632,Top=-252;
 Rect(Left,Top,876,504,Ink);
 for(int i=1;i<24;i++)Stroke({Left+i*36.5,Top},{Left+i*36.5,Top+504.},Grid,.7);
 for(int i=1;i<14;i++)Stroke({Left,Top+i*36.},{Left+876,Top+i*36.},Grid,.7);
 Border(Left,Top,876,504,Line);
 const TCHAR* Tabs[]={TEXT("一层"),TEXT("二层"),TEXT("天台"),TEXT("四院"),TEXT("三层"),TEXT("四层"),TEXT("五层"),TEXT("六层"),TEXT("七层"),TEXT("炽焰"),TEXT("符术"),TEXT("影时"),TEXT("灵愈")};
 int Tab=0;
 for(int i:{0,1,4,5,6,7,8,2,3,9,10,11,12}){
  double X=-194.+(Tab++-6.)*64.;
  Text(Tabs[i],X,294,1.14,Page==i?Gold:Pale);
  if(i==Page)Stroke({X-31.,318},{X+31.,318},Gold,2.);
  if(i==Here)Star({X-32.,294.},5.,Ice);
 }
 Text(TEXT("北"),204,-225,1.12,Pale);
 Star({204,-184},17,Gold);Circle({204,-184},13.,Line);
 Stroke({204,-206},{204,-184},Ice,2.8);
 double Scale[]={6.95,27.1,19.86,2.29,19.5,19.5,19.5,19.5,19.5,6.6,7.3,7.,6.02};
 FVector2D Origin[]={{-207,28},{-130,54},{-198,0},{-196,-89},{-343,86},{-194,86},{-194,86},{-194,86},{-194,86},{431,237.6},{-1004,342},{443,-742},{-802,-576}};
 bool IsPact=Here==0&&Page==0&&W->InsideWell(Position);
 bool IsVault=Here==5&&Page==5&&Position.Z< -3&&W->PawPermit;
 const int House=W->HouseInterior();
 bool Local=House>=0&&Here==Page&&Page==9+House&&W->DetailedPlan;
 if(Page==9){Scale[Page]=6.24;Origin[Page]={347.,215.};}
 if(Page==11){Scale[Page]=3.74;Origin[Page]={166,-271};}
 if(IsPact){Scale[0]=10.36;Origin[0]={-178,97};}
 if(IsVault){Scale[Page]=28.5;Origin[Page]={-90,45};}
 if(Local){
  const FVector2D Centre[]={{-121,-29},{116,-18},{-120,96.7},{128,80}};
  const double DetailScale[]={14.7,14.8,20.5,20.3};
  Scale[Page]=DetailScale[House];
  Origin[Page]=FVector2D(-194,0)-Centre[House]*Scale[Page];
 }
 auto P=[&](double X,double Y){return Origin[Page]+FVector2D(X,Y)*Scale[Page];};
 auto Box=[&](double X,double Y,double B,double H,FLinearColor Color){
  FVector2D A=P(X-B*.5,Y-H*.5);
  Rect(A.X,A.Y,B*Scale[Page],H*Scale[Page],Color);
  Border(A.X,A.Y,B*Scale[Page],H*Scale[Page],Gold);
 };
 auto Route=[&](std::initializer_list<FVector2D> Way){
  auto Prev=*Way.begin();
  for(auto V:Way){
   auto A=P(Prev.X,Prev.Y),B=P(V.X,V.Y),Delta=B-A;
   const double Len=Delta.Size();
   for(double i=0;i<Len;i+=10){
    Stroke(A+Delta*(i/Len),A+Delta*(FMath::Min(i+5.,Len)/Len),Ice,1.75);
   }
   Prev=V;
  }
 };
 auto Pin=[&](double X,double Y,double DX,double DY,const TCHAR* Name,bool Done=false){
  FVector2D A=P(X,Y),B=A+FVector2D(DX,DY);
  FLinearColor T=Done?Ice:Gold;
  Stroke(A,B,Line);
  Rect(B.X-7.5*FCString::Strlen(Name)-8.,B.Y-12.,15.*FCString::Strlen(Name)+16.,24.,Pane);
  Text(Name,B.X,B.Y,1.01,Done?Ice:Pale);
  Circle(A,7,T,1.3);Star(A,4,T);
 };
 auto Hint=[&](int I,const TCHAR* Title,const TCHAR* A,const TCHAR* B,bool Done=false){
  double Y=-132+I*123;
  Star({285,Y},Done?9:6,Done?Ice:Gold);
  Text(Title,306,Y,1.32,Done?Ice:Gold,false);
  Text(A,306,Y+35,1.095,Pale,false);
  Text(B,306,Y+62,1.095,Pale,false);
 };
 Text(IsPact?TEXT("北阶 · 四席巡检"):IsVault?TEXT("地下密室"):Local?TEXT("宿舍楼层路线"):Pages[Page],277,-230,1.96,Gold,false);
 Stroke({277,-190},{628,-190},Line);
 if(IsPact){
  Box(-2.68,-24.98,12.,12.,Room);Box(-2.68,-24.98,6.,6.,Ink);
  Circle(P(0,0),119,Line);Circle(P(0,0),94,Gold);Circle(P(0,0),22,Sky);
  Route({{1.82,-8.2},{1.82,-29.48},{-7.18,-29.48},{-7.18,-20.48},{1.82,-20.48},{1.82,-17.7},{0.,-17.7},{0.,-9.8}});
  Pin(1.82,-8.84,127,-35,TEXT("北阶封门"),W->JointOpening);
  Pin(-2.68,-24.98,-132,-32,TEXT("悬钟井 · 两圈"));
  for(int i=0;i<4;i++){
   const int x=i>=2?1:-1,y=(i==1||i==2)?1:-1;
   Pin(x*5.495,y*5.495,x*104,y*17,TEXT("旧界碑"),!!(W->FieldMarks&(1<<i)));
  }
  Pin(0,0,-198,4,TEXT("封印刻痕"),W->ArcRecord[19]);
  Hint(0,TEXT("北阶井道"),TEXT("沿壁绕行两圈，到井底南侧石拱。"),TEXT("此处与四层铜笼不相通。"),Position.Z< -27);
  Hint(1,TEXT("查验石刻"),TEXT("四座界碑各有一道旧刻痕。"),TEXT("核对后到中心封印旁，不触碰锚点。"),W->FieldMarks==15);
  Hint(2,TEXT("原路上行"),TEXT("出口在北。穿过石拱到井底，"),TEXT("转向西侧，沿铜扶手拾级而上。"),W->ArcRecord[19]);
 }else if(IsVault){
  Box(-7.7,-2,12.18,12.25,Room);Box(2.43,0,8.1,8.2,Green);Box(-7.7,5.5,2.54,2.54,Oak);
  for(double X:{-9.725,-5.675})for(double Y:{-4.053,.053})Circle(P(X,Y),10.7,Line,3.);
  Route({{-7.7,5.5},{-7.7,-4.1},{-7.7,-1.73},{-3.88,-1.73},{-3.88,0},{3.27,0}});
  Pin(-7.7,-5.6,-132,-25,TEXT("《时蚀抄本》封签"),W->ReadCase);
  Pin(-10.52,3.61,-113,-14,TEXT("封印拓样"),W->CheckedSeal);
  Pin(-7.7,5.5,110,7,TEXT("铜索升降笼"));
  Pin(4.68,0,-27,72,TEXT("封存档案库"),W->ReadRoll);
  Hint(0,TEXT("北侧封签"),TEXT("在展柜前核对抄本封签。"),TEXT("未经许可不得打开原本。"),W->ReadCase);
  Hint(1,TEXT("东侧目录"),TEXT("从柱间绕到东门。"),TEXT("桌上摊着移交簿。"),W->ReadRoll);
  Hint(2,TEXT("古战场常封"),TEXT("南墙陈列四席封印的拓样。"),TEXT("只有四位首席能共同开启。"),W->CheckedSeal);
 }else if(Local){
  if(House==0){
   Route({{-107.5,-19},{-113.4,-18.2},{-125.9,-24.5},{-132.4,-25.9},{-131.7,-31.1},{-126.4,-30.3},{-126.1,-32.7},{-131.3,-33.5},{-130.7,-37.9},{-128.2,-39.1}});
   Pin(-107.5,-19,79,-45,TEXT("旧宿舍"));
   Pin(-126.2,-31.6,121,-13,TEXT("折返梯 × 2"));
   Pin(-130.7,-25.6,-94,25,TEXT("起居间"));
   Pin(-128.2,-39.1,-100,0,TEXT("烘衣架"),W->HouseWork[0]);
   Hint(0,TEXT("耐火连廊"),TEXT("从原寝室沿连廊向西。"),TEXT("穿过起居厅，沿西墙去楼梯。"));
   Hint(1,TEXT("上两层"),TEXT("转过楼梯平台从另一侧上楼。"),TEXT("绕回同一侧再走一层。"));
   Hint(2,TEXT("三层烘衣间"),TEXT("沿过道向北走到晾衣架。"),TEXT("按 E 检查衣物。"),W->HouseWork[0]);
  }else if(House==1){
   Route({{120,-31.56},{119,-32.2},{114.7,-26.1},{121.3,-21.4},{117.4,-14.1},{112.7,-8},{109.9,-10},{113.3,-14.9},{114.9,-13.8},{111.4,-9},{114.4,-6.9},{118.6,-12.8}});
   Pin(120,-31.56,-124,15,TEXT("原寝室"));
   Pin(121.3,-21.4,104,-12,TEXT("装订廊"));
   Pin(109.9,-10,-108,-22,TEXT("折返梯"));
   Pin(118.6,-12.8,110,25,TEXT("二层活字"),W->HouseWork[1]);
   Hint(0,TEXT("顺着书页走"),TEXT("出原寝室先向西南。"),TEXT("在通道转角向左再向右。"));
   Hint(1,TEXT("临庭楼梯"),TEXT("穿过光庭，绕到最西侧。"),TEXT("沿梯上楼，回头走向印台。"));
   Hint(2,TEXT("校对印样"),TEXT("字模放在台上。"),TEXT("靠近按 E 检查。"),W->HouseWork[1]);
  }else if(House==2){
   Route({{-121.36,88.76},{-122.4,91.7},{-122,95.9},{-120.2,102.1},{-122,95.9},{-119.9,95.3},{-117.9,102.1},{-115.9,101.5},{-118,94.7},{-121.9,95.8},{-120.2,101.9},{-122.9,102.7}});
   Pin(-121.36,88.76,-94,8,TEXT("回廊口"));
   Pin(-121.9,95.8,-113,-35,TEXT("乐室"));
   Pin(-115.9,101.5,103,-36,TEXT("折返平台"));
   Pin(-122.9,102.7,-103,24,TEXT("临窗寝室"),W->HouseWork[2]);
   Hint(0,TEXT("一层乐室"),TEXT("从旧寝室深入南侧长廊。"),TEXT("向东找到楼梯。"));
   Hint(1,TEXT("二层南窗"),TEXT("上楼向西，绕回南侧窗边。"),TEXT("留意桌边的耳塞。"));
   Hint(2,TEXT("隔夜记录"),TEXT("按 E 翻看投诉簿。"),TEXT("顺原路下楼。"),W->HouseWork[2]);
  }else{
   Route({{125.9,82.97},{127.8,82.6},{130.6,76.2},{128.8,75.4},{130.6,76.2},{129,80.2},{131.4,81.1},{134.2,74.7},{129.1,72.6},{127.5,76.4},{127.2,78.8},{125.4,82.8},{123.3,85.8},{122.5,85.5}});
   Pin(125.9,82.97,-116,-28,TEXT("标本墙"));
   Pin(128.8,75.4,-126,-25,TEXT("洗衣间"));
   Pin(134.2,74.7,101,5,TEXT("采光天井"));
   Pin(122.5,85.5,-98,32,TEXT("花窗寝室"),W->HouseWork[3]);
   Hint(0,TEXT("绕过花井"),TEXT("向北可去雨水洗衣间。"),TEXT("循花井外缘的台阶上楼。"));
   Hint(1,TEXT("藤廊"),TEXT("上层平台折回西南。"),TEXT("花窗旁有轮值册。"));
   Hint(2,TEXT("照料新苗"),TEXT("按 E 翻看明天的轮值。"),TEXT("循楼梯回标本墙。"),W->HouseWork[3]);
  }
 }else if(Page==0){
  Box(0,0,12,12,Room);Box(24,0,36,6,Room);
  Box(-49.44,-11.25,11.88,12.64,Room);
  Box(-31.5,-9.5,24,23.5,Oak);Box(-12.75,-2.36,13.5,6.98,Oak);
  Box(0,-10.875,7.27,9.75,Green);
  Box(24,-9,12,12,Green);Box(36,-9,12,12,Green);Box(13.96,-9,8.08,12,Room);
  Box(0,11,9.04,10,Room);
  Box(44,0,4,5,Room);Box(53,0,14,10,Green);
  Box(53.50,2.3,4.5,.95,Oak);Box(52.25,-3.28,1.5,2.5,Room);Box(56.4,-3.28,1.5,2.5,Room);
  for(int i=0;i<8;i++)Stroke(P(-4.,6.6+i*.6),P(4.,6.6+i*.6),Line);
  for(double X:{-28.75,-25.4,-34.25,-37.6}){
   Stroke(P(X,-2.1),P(X,-7.13),Line,5);
   Stroke(P(X,-10.86),P(X,-17.1),Line,5);
  }
  Route({{0,0},{24,0},{24,-8},{36,-8},{36,0},{24,0}});
  Route({{0,0},{0,-7.47},{-1.76,-7.47},{-1.76,-14.36}});
  Route({{0,0},{-4,-3.5},{-9,-3.5},{-14,-.4},{-31.5,-.4},{-31.5,-9},{-41.2,-9}});
  Route({{0,0},{0,16}});
  Route({{36,0},{43.84,0},{53.5,0},{53.5,1.16}});
  Pin(-30,-3,0,80,TEXT("西翼餐厅"),W->SeenMeals);
  Route({{-41.2,-9.27},{-41.2,-14.95},{-49,-14.95},{-50.3,-12.89},{-52.56,-11.25},{-52.54,-7.8}});
  Pin(-41.4,-9.27,55,0,TEXT("传菜台"),W->Cooked||W->TastedBun);
  Pin(-50.3,-11.25,0,-84,TEXT("西厨 · 麦穗拱"),(W->StationChecks&448)==448);
  Pin(-31.5,-19.,0,-34,TEXT("壁炉"),W->Warmed);
  Pin(-4.78,0,-71,69,TEXT("观星许可"),W->Permit);
  Pin(0,-14.36,0,-61,TEXT("北阶"));
  Pin(1.82,-8.88,97,-68,TEXT("四席封门"),W->JointOpening);
  Pin(0,5.96,67,71,TEXT("正门"));
  Pin(14.56,-8,-18,-112,TEXT("教导办公室"),W->StampRead);
  Pin(24,-10.25,0,-91,TEXT("星爪接待厅"),W->Posted&&W->Rang);
  Pin(36,-8,0,-84,TEXT("晴窗陪伴室"),W->Task>=4);
  Pin(43.84,-1.96,-36,85,TEXT("西廊定位符"),W->Calling||W->MatchedWard);
  Box(53.5,-12.3,13.3,13.97,Room);
  Route({{48.15,0},{48.15,-6.5},{50,-6.5},{50,-15.74},{57,-15.74},{57,-12.15}});
  Pin(54,-12.5,0,-81,TEXT("心理医疗部"),W->ArcRecord[33]);
  Pin(53.5,1.16,0,97,TEXT("医疗部"),W->MatchedWard);
  Pin(0,16,0,50,TEXT("五芒星广场"));
  Hint(0,TEXT("去听晨课"),TEXT("大厅北侧沿地毯上四段台阶。"),TEXT("进图书馆向右，从西门进教室。"),W->PracticeDone);
  if(W->Calling) Hint(1,TEXT("定位演练"),TEXT("往东穿过石拱，靠近右侧值班台。"),TEXT("用交接簿确认西廊符文的位置。"));
  else if(W->Invited)Hint(1,TEXT("医疗部值班"),TEXT("沿东廊走到底，左墙是定位符。"),TEXT("开启无声演练后去值班台复位。"),W->MatchedWard);
  else Hint(1,TEXT("东翼来访"),TEXT("沿金爪印进门，右侧按铃。"),TEXT("左侧投信，正中可取来访签。"),W->Invited);
  if(Position.X>40.)Hint(2,TEXT("心理医疗部"),TEXT("西廊定位符以东，穿北面的绿门。"),TEXT("先看公告，合上内窗再去会谈席。"),W->ArcRecord[33]);
  else if(Position.X < -44.)Hint(2,TEXT("后厨的味道"),TEXT("炉边观察烹饪阵，往南看砝码。"),TEXT("从麦穗拱返回，传菜台上取面包。"),(W->StationChecks&448)==448);
  else if(Position.X < -21.)Hint(2,TEXT("西翼面包房"),TEXT("沿西墙到传菜台，向北穿麦穗拱。"),TEXT("在炉边按 E，回餐厅取面包。"),W->TastedBun);
  else Hint(2,TEXT("西翼晚餐"),TEXT("许可台右边开门，循麦穗前往。"),TEXT("沿西墙传菜台向北可进后厨。"),W->TastedBun);
 }else if(Page==1){
  Box(0,0,11.96,12,Room);Box(9,-1.34,6,8.12,Oak);
  Box(-6.50,-3.7,1.1,1.91,Green);Box(-12.235,-1.62,10.43,8.16,Green);
  auto Shade=P(-17.45,-.95);
  for(double Step=0;Step<3.4;Step+=.032)
   Stroke(P(-17.47,-.95+Step),P(-14.05-3.4+Step,-.95+Step),Ink,1.6);
  Stroke(Shade,P(-14.05,2.45),Gold);
  for(double X:{-10.39,-14.45})for(double Y:{-4.807,-1.628})Box(X,Y,2.45,.7,Ink);
  Box(-10.6,.61,3.02,.95,Oak);
  Box(-3.2,2.47,3.04,3.04,Ink);Circle(P(-3.2,2.47),35.,Gold);
  Box(2.16,-1.82,1.91,1.22,Ink);
  Route({{0,-6},{0,-3.7},{-8.04,-3.7},{-8.04,-.5},{-10.6,-.5}});
  Route({{0,-3.7},{0,2.47},{-3.2,2.47}});
  Route({{0,-3.7},{2.09,-3.19},{3.97,-3.13},{4.04,-2.35},{10.53,-2.35}});
  Pin(-10.6,.61,-17,93,TEXT("控火讲台"),W->PracticeDone);
  Pin(-14.45,-4.8,22,-81,TEXT("公共教室"));
  Pin(0,-6,0,-64,TEXT("北阶"));
  Pin(2.16,-1.82,27,66,TEXT("图书馆地志"),W->ReadBook);
  Pin(-3.2,2.47,-92,70,TEXT("金环升降台"),W->Top||W->Tuned);
  Pin(9,-1,0,91,TEXT("喵白"),W->Touches>0);
  Pin(11.61,-2.35,-67,-119,TEXT("猫咖角"));
  Hint(0,TEXT("风中的灯"),TEXT("讲台前按 E 点灯，W 添火，S 收火。"),TEXT("累计稳焰五秒，铃响按 E 熄灯。"),W->PracticeDone);
  Hint(1,TEXT("猫咖角"),TEXT("窗前小笺有喵白留下的叮嘱。"),TEXT("沿桌往东，可以冲一杯咖啡。"),W->FoundCup);
  Hint(2,TEXT("观星之路"),TEXT("升降台上 F 逐层上行，G 下行。"),TEXT("按 E 可核验许可，直达星辰天台。"),W->Top||W->Tuned);
 }else if(Page==2){
  const auto Center=P(0,0);
  for(double R:{208.,197.,135.,97.,46.})Circle(Center,R,R>195?Gold:Line);
  for(int i=0;i<48;i++)Stroke(Center+FVector2D(i%4?187.:175.,0).GetRotated(i*7.5),Center+FVector2D(196,0).GetRotated(i*7.5),Line);
  for(int i=0;i<5;i++)Stroke(Center+FVector2D(0,-130).GetRotated(i*72.),Center+FVector2D(0,-130).GetRotated((i+2)*72.),Line);
  Box(-3.2,2.47,3,3,Room);
  Route({{-3.2,2.47},{0,2.47},{0,0},{2.32,-.04}});
  Pin(-3.2,2.47,-175.,96.,TEXT("返回图书馆"));
  Pin(-4.65,-3.05,-167.,-69.,TEXT("浑天仪"),W->Tuned);
  Pin(6.55,-3.85,123.,-65.,TEXT("望远镜"));
  Pin(2.32,-.04,141.,-23.,TEXT("目镜控制台"));
  Pin(6.35,3.42,123.,57.,TEXT("星图桌"),W->CopiedMarks);
  Pin(-.75,-6.78,0,-79.,TEXT("望向西北钟楼"));
  Hint(0,TEXT("北栏观星"),TEXT("面向北，左手浑天仪，右手望远镜。"),TEXT("靠近按 E 转动星环或望向夜空。"),W->Tuned);
  Hint(1,TEXT("塔尖鸣钟"),TEXT("白天从北侧向西北望去。"),TEXT("按 N 入夜，看钟摆随钟声晃动。"));
  Hint(2,TEXT("四院方位"),TEXT("西北炽焰，东北符术，西南影时。"),TEXT("东南灵愈。从广场四桥分别前往。"));
 }else if(Page==3){
  Box(0,32,48,42,Room);Box(0,4,43,14,Oak);
  auto C=P(0,32);Circle(C,39,Line);
  for(int i=0;i<5;i++)Stroke(C+FVector2D(0,-36).GetRotated(i*72.),C+FVector2D(0,-36).GetRotated((i+2)*72.),Gold);
  Route({{0,6},{0,24},{-32,24},{-43,19.5},{-59,-4},{-86,-31}});
  Route({{0,24},{32,24},{60,17.6},{66,11.7},{66,-17.3},{101,-45}});
  Route({{0,32},{-16,45},{-16,59},{-28,65},{-61,67},{-72,69},{-99,96}});
  Route({{0,32},{16,45},{16,57},{84,92},{89,105},{97,109},{110,122}});
  for(auto Q:{P(-86,-31),P(101,-45),P(-99,96),P(110,122)}){Circle(Q,25,Gold);Circle(Q,20,Line);}
  Circle(P(92,96),28,Green,4.);
  Pin(0,5,-10,-44,TEXT("主楼正门"));
  Pin(0,34,113,7,TEXT("五芒星广场"));
  Pin(-86,-31,-88,-2,TEXT("炽焰 · 训练场"),W->Solved[0]);
  Route({{101,-45},{111,-47},{133,-49}});Route({{88,86},{84,73}});
  Pin(133,-49,0,47,TEXT("悬浮研究室"),W->InkDone);
  Pin(84,73,74,-12,TEXT("治愈蔷薇"),W->RoseHeard&&W->BedRead);
  Pin(101,-45,-34,-37,TEXT("符术 · 院舍"),W->Solved[1]);
  Pin(-99,96,-80,3,TEXT("影时 · 回廊"),W->Solved[2]);
  Pin(92,96,-72,-8,TEXT("愈园喷泉"),W->WishMade);
  Pin(110,122,84,2,TEXT("灵愈 · 温室"),W->Solved[3]);
  Hint(0,TEXT("北侧两院"),TEXT("由广场西桥去炽焰，东桥去符术。"),TEXT("从符术院舍侧门上楼到研究室。"),W->Solved[0]&&W->Solved[1]);
  Hint(1,TEXT("南侧两院"),TEXT("南面两座桥分别去影时和灵愈。"),TEXT("从愈园外廊东南侧步行至温室。"),W->Solved[2]&&W->Solved[3]);
  Hint(2,TEXT("拜访四位首席"),TEXT("在训练台、符文台、回廊与温室，"),TEXT("靠近教授按 E 交谈，Esc 告辞。"));
 }else if(Page>=9){
  auto Unit=[&](int i,double X,double Y,double DX,double DY,const TCHAR* Label){
   auto V=P(X,Y);
   if(V.X<Left+15||V.X>Left+829||V.Y<Top+14||V.Y>Top+473)return;
   Box(X,Y,6,4,Room);Pin(X,Y,DX,DY,Label,W->Sites[i]);
  };
  if(Page==9){
   Route({{-67,-12},{-86,-31},{-94,-33},{-99,-37},{-104,-44},{-96,-49},{-79,-64}});
   Route({{-86,-31},{-96,-20},{-106,-19},{-106,-15},{-108,-11}});
   Circle(P(-86,-31),63,Gold);
   Unit(0,-104,-44,-90,-24,TEXT("05 炽星塔 · 西梯"));
   Unit(1,-79,-64,104,6,TEXT("06 净火祭坛"));
   Unit(6,-108,-11,-115,0,TEXT("08 耐火宿舍"));
   Route({{-87,-57},{-76,-48},{-67,-51},{-66,-37}});
   Route({{-66,-37},{-62,-34},{-46,-33},{-34,-34},{-29.69,-28.29}});
   Circle(P(-46.49,-33.34),42,Gold);
   Pin(-46.49,-33.34,12,-79,TEXT("护炉塔"),W->TemperedAt>0);
   Pin(-29.69,-28.29,6,44,TEXT("观龙台"),W->ScopedAt>0);
   Pin(-67,-51,61,17,TEXT("锻造课"),W->ArcRecord[7]);
   Pin(-86,-31,109,5,TEXT("07 黑曜石训练场"),W->Solved[0]);
   Hint(0,TEXT("从训练台出发"),TEXT("姚尔教授在黑曜石实训台东侧。"),TEXT("右侧拱门连接炽星塔，西南去宿舍。"),W->Solved[0]);
   if(Position.Z>7.&&Position.X< -88.)Hint(1,TEXT("顶层祭坛"),TEXT("量室记刻度，观测环查火线。"),TEXT("顶层仅可读告示，试炼需导师带领。"),(W->StationChecks&15)==15);
   else Hint(1,TEXT("炽星塔"),TEXT("誓印台西侧上楼，东阶去露天祭坛。"),TEXT("向上经整备室和量室到观测环。"),W->Sites[0]);
   if(Position.Z>6.5&&Position.X>-87.)Hint(2,TEXT("从侧桥去锻造课"),TEXT("登上工坊木梯，向右穿过高廊。"),TEXT("回火试验炉旁上楼，东拱外观龙。"),W->ArcRecord[7]);
   else Hint(2,TEXT("引火"),TEXT("带着火光靠近露天祭坛。"),TEXT("按 E 点亮中央的练习火盆。"),W->Sites[1]);
  }else if(Page==10){
   Route({{80,-28},{101,-45},{107,-48},{112,-47},{128,-47},{134,-50}});
   Circle(P(101,-45),51,Gold);
   Box(112,-48,4,6,Green);
   Unit(2,100,-46,-95,-78,TEXT("09 符文立方"));
   Pin(101,-45,-94,3,TEXT("11 青金石院舍"),W->Solved[1]);
   Route({{112,-51},{110,-61},{113,-70}});
   Pin(113,-70,43,8,TEXT("调试辅塔"),W->ArcRecord[25]);
   Pin(112,-47,6,68,TEXT("折返楼梯"));
   Pin(134,-50,67,-57,TEXT("10 悬浮研究室"),W->InkDone);
   Route({{101,-45},{106,-42},{125,-28}});
   Unit(7,126,-27,80,16,TEXT("12 符术宿舍"));
   if(Position.X<108.&&Position.X>89.&&Position.Y< -36.&&(W->StationChecks&32))Hint(0,TEXT("心绪回廊"),TEXT("走近环廊墙上的青金石嵌纹。"),TEXT("面向刻纹按 E，换一种心境。"),(W->StationChecks&512)!=0);
   else if(Position.X<108.&&Position.X>89.&&Position.Y< -36.)Hint(0,TEXT("柜上的蓝星"),TEXT("读刘玄希教授身后的原纹。"),TEXT("到东柜按 E，拨到相同的刻度。"),(W->StationChecks&32)!=0);
   else Hint(0,TEXT("书架后的通道"),TEXT("刘玄希教授在符文台北侧。"),TEXT("沿地面光带上楼。"),W->Solved[1]);
   if(Position.Z>25.)Hint(1,TEXT("楼梯顶北侧长桥"),TEXT("先看左侧故障记录，再循线向右。"),TEXT("调好感应条件，在后厅验证门扇。"),W->ArcRecord[25]);
   else Hint(1,TEXT("向西进符文立方"),TEXT("三阶门槛后是符文计算机。"),TEXT("编排回路，离开再走近。"),W->Sites[2]);
   Hint(2,TEXT("向东过高桥"),TEXT("悬浮研究室里有三种载体。"),TEXT("在台前按 E 落笔并观察。"),W->InkDone);
  }else if(Page==11){
   Box(-95,33,22,38,Green);
   Circle(P(-75,46),26,Gold);
   Route({{-61,67},{-68,68},{-69.4,54.9},{-75,54.9},{-75,46}});
   Route({{-75,54.9},{-95,54.9},{-95,46}});
   Route({{-68,68},{-72,69},{-80,77}});
   Pin(-95,33,-112,2,TEXT("网球场"),W->HitGround);
   Pin(-75,46,95,-27,TEXT("露台 · 长笛匣"),W->FluteVisited);
   Route({{-80,77},{-99,96},{-111,84}});
   Route({{-99,96},{-89,102},{-77,100},{-73,88}});
   Route({{-77,100},{-77,113},{-81,118},{-85,128},{-90,120}});
   Circle(P(-99,96),47,Gold);Circle(P(-90,120),68,Line);
   Route({{-105,89},{-117,111},{-127,123}});
   Pin(-127,123,-66,-32,TEXT("时序观测"),W->ArcRecord[29]);
   Pin(-99,96,-105,13,TEXT("13 影月回廊"),W->Solved[2]);
   Unit(3,-90,120,-117,27,TEXT("14 错层楼梯 · 时间镜"));
   Unit(4,-73,88,98,0,TEXT("16 沙漏钟塔"));
   Route({{-111,84},{-115,87},{-121,89}});
   Unit(8,-121,89,-68,-44,TEXT("15 影时宿舍"));
   Hint(0,TEXT("回廊的两条支路"),TEXT("从影月回廊实训台向北找马舒羽。"),TEXT("向北是钟塔，向南是错层楼梯。"),W->Solved[2]);
   Hint(1,TEXT("时间镜"),TEXT("走上第一层平台，转向内侧。"),TEXT("按 E 后侧身移动，看影子跟过来。"),W->Sites[3]);
   if(Position.X< -103.)Hint(2,TEXT("影月回廊外缘的弯桥"),TEXT("拉动横轨灯，在屏风旁寻找退路。"),TEXT("穿过镜廊，到弧窗前核对时刻。"),W->ArcRecord[29]);
   else Hint(2,TEXT("钟塔底座"),TEXT("在锥形沙漏下仰望。"),TEXT("按 E 放下星砂。"),W->Sites[4]);
  }else{
   Route({{73,86},{81,91},{88,84},{85,73}});
   Route({{88,84},{95,84},{103,92},{119,89},{124,83}});
   Route({{81,91},{81,101},{92,108},{97,107},{110,122}});
   Circle(P(92,96),73,Green,3.);
   Pin(92,96,-100,0,TEXT("17 愈园喷泉"),W->WishMade);
   Route({{110,122},{120,110},{135,105}});
   Pin(133,104,116,-5,TEXT("温室课堂"),W->ArcRecord[3]);
   Pin(110,122,89,0,TEXT("18 玻璃温室"),W->Solved[3]);
   Pin(85,73,-105,-4,TEXT("19 治愈蔷薇"),W->RoseHeard&&W->BedRead);
   Unit(5,124,83,94,-26,TEXT("20 临园宿舍"));
   Hint(0,TEXT("沿喷水池外廊绕行"),TEXT("白石拱门外是蔷薇花圃。"),TEXT("听花唱歌，再去另一侧看养护册。"),W->RoseHeard&&W->BedRead);
   Hint(1,TEXT("东北侧的种植廊桥"),TEXT("沿着盆花走到临园宿舍。"),TEXT("窗边的桌上有一株新苗。"),W->Sites[5]);
   if(Position.X>107.)Hint(2,TEXT("温室教学廊"),TEXT("按顺序观察罩中花、试剂和苗床。"),TEXT("到最远的窗边核对修复簿。"),W->ArcRecord[3]);
   else Hint(2,TEXT("东南门通往玻璃温室"),TEXT("在门前按 E 登记参访。"),TEXT("沿路到温室中央拜访沈惟教授。"),W->Solved[3]);
  }
 }else{
  int Level=Page-1;
  Box(0,0,12,12,Room);Box(0,-10.61,6.52,9.23,Oak);
  Box(-3.2,2.47,3.1,3.1,Green);
  for(int i=0;i<10;i++)Stroke(P(-2.9,-10.-i*.32),P(2.9,-10.-i*.32),Line);
  Route({{-3.2,2.47},{0,2.47},{0,-8.7},{-1.56,-8.7},{-1.56,-14},{1.56,-14},{1.56,-8.7}});
  Pin(0,-13.8,-129,-2,TEXT("折返北阶"));
  Pin(-3.2,2.47,-105,8,TEXT("升降台"));
  if(Level==3){
   Box(13.19,0,13.6,11.60,Green);
   Box(16.56,0,5.66,10.65,Oak);
   Route({{0,0},{16.17,0},{16.17,-3.44}});
   Box(-10,-.48,5.7,6.42,Green);Route({{0,0},{-1.52,-.48},{-10.,-.48}});
   Pin(-10,-.48,-11,-94,TEXT("校勘室"),W->ArcRecord[36]);
   Pin(10,0,0,-135,TEXT("首席办公廊"));
   Pin(16.17,-4.03,74,-65,TEXT("阶梯教室"),W->Notes[1]);
   Pin(3.37,3.51,-7,58,TEXT("四席会议簿"),W->Notes[0]);
  }else{
   const FVector2D Q[]={{0,5.04},{3.39,3.94},{3.13,-2.62},{2.72,-2.43}};
   const TCHAR* Station[]={TEXT("核验台"),TEXT("压制叶片"),TEXT("分光棱镜"),TEXT("星象记录")};
   FVector2D Marker=Q[Level-4];Pin(Marker.X,Marker.Y,105,4,Station[Level-4],W->Notes[Level-2]);
  }
  Hint(0,TEXT("高窗北阶"),TEXT("面向北窗，左侧阶梯上行。"),TEXT("穿过折返平台，从另一侧回到主楼。"));
  Hint(1,TEXT("金环升降台"),TEXT("隔着门栅按 E 可召回升降台。"),TEXT("进站按 F 上行、G 下行、E 回二层。"));
  if(Level==4){
   if(W->PawPermit){
    Route({{0,2.47},{0,5.72},{-7.7,5.5}});Pin(-7.7,5.5,-111,7,TEXT("铜索升降笼"),W->GateReady);
    Hint(2,TEXT("地下两库"),TEXT("按 E 解锁南墙，过门向右走。"),TEXT("站到铜笼中央按 E 下行。"),W->GateReady);
   }else Hint(2,TEXT("向喵白申请"),TEXT("东翼投信、按铃、领签后去办公室。"),TEXT("签名拿回执，再回书桌申请和收批复。"));
  }else if(Level==3)Hint(2,TEXT("古战场巡检"),TEXT("会议簿登记，向四间办公室呈交。"),TEXT("四席共同开启一层北阶右侧的门。"),W->Chiefs==15);
  else Hint(2,TEXT("通行权限"),TEXT("研究室仅开放参观路线。"),TEXT("地下密室需喵白批准的爪印令牌。"));
 }
 if(OnMap){
  auto C=P(Position.X,Position.Y);
  FVector2D V=FVector2D(1,0).GetRotated(W->GetControlRotation().Yaw);
  Circle(C,15+1.4*FMath::Sin(4*W->Elapsed),Sky,2.);
  for(double Angle:{-139.,139.}){
   auto Tail=C+V.GetRotated(Angle)*11;
   Stroke(C+V*13.,Tail,Ice,3.3);Stroke(C,Tail,Ice,3.3);
  }
 }
 Text(House>=0&&Here==Page?(Local?TEXT("E  查看全院    /    虚线为各层路线"):TEXT("E  展开宿舍路线")):OnMap?TEXT("青色箭头标示位置与朝向"):TEXT("按空格回到当前区域"),278,204,1.08,Ice,false);
 Text(TEXT("左右键换页    M 或 Esc 收起"),278,294,1.19,Gold,false);
}
