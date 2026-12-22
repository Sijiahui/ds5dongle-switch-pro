using System;
using System.Runtime.InteropServices;
using Microsoft.Win32.SafeHandles;
class Speed {
 [DllImport("cfgmgr32.dll",CharSet=CharSet.Unicode)] static extern int CM_Get_Device_Interface_ListW(ref Guid g,string id,[Out] char[] buf,int n,int flags);
 [DllImport("kernel32.dll",CharSet=CharSet.Unicode)] static extern SafeFileHandle CreateFileW(string p,uint access,int share,IntPtr sa,int mode,int f,IntPtr t);
 [DllImport("kernel32.dll")] static extern bool DeviceIoControl(SafeFileHandle h,uint code,byte[] b,int n,[Out] byte[] o,int m,out int count,IntPtr ov);
 static void Main(){
 Guid g=new Guid("f18a0e88-c30c-11d0-8815-00a0c906bed8");
 char[] c=new char[65536];int hits=0,ports=0;
 Console.WriteLine(DateTime.UtcNow.ToString("o"));
 if(CM_Get_Device_Interface_ListW(ref g,null,c,c.Length,0)!=0)throw new Exception("hub enumeration");
 foreach(string s in new string(c).Split(new char[]{'\0'},StringSplitOptions.RemoveEmptyEntries))
 using(var h=CreateFileW(s,0,3,IntPtr.Zero,3,0,IntPtr.Zero)){
 if(h.IsInvalid)continue;
 for(int i=1;i<=255;i++){
 byte[] b=new byte[4096];b[0]=(byte)i;int n;
 if(!DeviceIoControl(h,0x220448,b,b.Length,b,b.Length,out n,IntPtr.Zero)||n<35)break;
 ports++;
 int v=BitConverter.ToUInt16(b,12),p=BitConverter.ToUInt16(b,14);
 if((v==0x54c&&p==0xce6)||(v==0x349b&&p==0x6160)){
 hits++;Console.WriteLine("{0:X4}:{1:X4} speed={2} (1=Full,2=High) bcdUSB={3:X4} EP0={4}",v,p,b[23],BitConverter.ToUInt16(b,6),b[11]);}
 }
 }
 Console.WriteLine("ports={0} matches={1}",ports,hits);
 }
}
