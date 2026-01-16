#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <filesystem>
#include <cstdlib>

using namespace std;
namespace fs = std::filesystem;

static string trim(const string& s)
{
	size_t a=0,b=s.size();
	while(a<b && isspace((unsigned char)s[a])) a++;
	while(b>a && isspace((unsigned char)s[b-1])) b--;
	return s.substr(a,b-a);
}
static vector<string> split_csv(const string& s)
{
	vector<string> v;
	string x;
	stringstream ss(s);
	while(getline(ss,x,','))
		v.push_back(trim(x));
	return v;
}

int main()
{
	ifstream fin("space.txt");
	string line,p1,p2;
	vector<string> v1,v2;

	getline(fin,line);
	while(line[0]=='#') getline(fin,line);
	p1=trim(line.substr(0,line.find('=')));
	v1=split_csv(line.substr(line.find('=')+1));

	getline(fin,line);
	while(line[0]=='#') getline(fin,line);
	p2=trim(line.substr(0,line.find('=')));
	v2=split_csv(line.substr(line.find('=')+1));

	string HOME=getenv("HOME");
	string SNIPER=HOME+"/snipersim";
	string BASECFG=SNIPER+"/config/base.cfg";
	string GAINECFG=SNIPER+"/config/gainestown.cfg";
	string FFT=SNIPER+"/test/fft/fft";

	fs::create_directories("results");

	for(auto& a:v1)
	{
		for(auto& b:v2)
		{
			string dir="results/cache-size_" + a + "_assoc_" + b;
			fs::create_directories(dir);

			ofstream cfg(dir+"/config.txt");
			cfg<<p1<<"="<<a<<"\n";
			cfg<<p2<<"="<<b<<"\n";

			string outdir = HOME + "/project/" + dir;
			string cmd =
				SNIPER+"/run-sniper --power -d " + outdir +
				" -c" + BASECFG +
				" -c" + GAINECFG +
				" -c \"" + p1 + "=" + a + "\"" +
				" -c \"" + p2 + "=" +b + "\"" +
				" -- " + FFT +
				" > " + outdir + "/run.log 2>&1";

			cout << "Rulez: " << dir << endl;
			system(cmd.c_str());
		}
	}
	cout << "Explorare finalizata."<<endl;
	return 0;
}
