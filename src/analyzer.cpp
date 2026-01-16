#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <filesystem>
#include <algorithm>
#include <iomanip>

using namespace std;
namespace fs = std::filesystem;

static string trim(const string& s)
{
	size_t a=0, b=s.size();
	while(a < b && isspace((unsigned char)s[a])) a++;
	while(b > a && isspace((unsigned char)s[b - 1])) b--;
	return s.substr(a, b - a);
}
static bool try_parse_ll(const string& s, long long& out)
{
	try { out = stoll(s); return true; }
	catch (...) { return false; }
}
static bool starts_with(const string& s, const string& p)
{
	return s.size() >= p.size() && s.compare(0,p.size(), p) == 0; 
}
static bool try_parse_double(const string& s, double& out)
{
	try { out = stod(s); return true; }
	catch (...) { return false; }
}
static bool parse_first_number_after_key_ll(const string& line_in, const string& key, long long& v)
{
	string t = trim(line_in);
	if(!starts_with(t, key)) return false;
	string line = line_in;
	for(char&c : line) if (c== '|') c= ' ';
	stringstream ss(line);
	string tok;
	ss >> tok;
	while (ss >> tok)
	{
		long long x;
		if(try_parse_ll(tok,x))
		{
			v=x;
			return true;
		}
	}
	return false;
}
static bool parse_first_number_after_key_double(const string& line_in, const string& key, double& v)
{
	string t = trim(line_in);
	if(!starts_with(t, key)) return false;
	string line = line_in;
	for(char&c : line) if (c== '|') c=' ';
	stringstream ss(line);
	string tok;
	ss >> tok;
	while( ss >> tok)
	{
		double x;
		if(try_parse_double(tok,x))
		{
			v=x;
			return true;
		}
	}
	return false;
}
static bool parse_miss_rate_core0_percent(const string& line_in, double& miss_percent)
{
	size_t first_bar = line_in.find('|');
	if(first_bar == string::npos) return false;
	string rest = line_in.substr(first_bar + 1);
	size_t second_bar = rest.find('|');
	if(second_bar !=string::npos)
		rest= rest.substr(0, second_bar);
	rest = trim(rest);
	if(rest=="inf%" || rest.empty()) return false;
	if(rest.back() == '%')
		rest.pop_back();
	return try_parse_double(rest, miss_percent);
}
static bool parse_sim_out(const fs::path& simout, long long& cycles, double& ipc, double& miss_l1d, double& miss_l2, double&miss_l3)
{
	ifstream fin(simout);
	if (!fin) return false;
	cycles=-1;
	ipc=-1.0;
	miss_l1d=-1.0;
	miss_l2=-1.0;
	miss_l3=-1.0;
	string line;
	string current_cache= "";
	while(getline(fin,line))
	{
		string t= trim(line);
		parse_first_number_after_key_ll(t, "Cycles", cycles);
		parse_first_number_after_key_double(t,"IPC",ipc);

		if(starts_with(t,"Cache L1-D")) {current_cache= "L1-D"; continue; }
		if(starts_with(t,"Cache L2"))   {current_cache= "L2"; continue; }
		if(starts_with(t, "Cache L3"))  {current_cache= "L3"; continue; }

		if(!current_cache.empty())
		{
			if(starts_with(t, "miss rate"))
			{
				double m;
				if(parse_miss_rate_core0_percent(line,m))
				{
					if(current_cache == "L1-D") miss_l1d = m;
					if(current_cache == "L2") miss_l2= m;
					if(current_cache == "L3") miss_l3 = m;
				}
			}
		}
	}
	return(cycles !=-1 && ipc !=-1.0 && miss_l1d !=-1.0 && miss_l2 != -1.0 && miss_l3 != -1.0);
}
static bool parse_energy_total_j(const fs::path& poerstack, double& energy_j)
{
	ifstream fin(poerstack);
	if (!fin) return false;
	string line;
	while(getline(fin,line))
	{
		string t=trim(line);
		if(t.rfind("total", 0) == 0)
		{
			string word;
			stringstream ss(t);
			ss >> word;
			ss >> word;
			ss >> word;
			ss >> word;
			if(!try_parse_double(word, energy_j)) return false;
			return true;
		}
	}
return false;
}
static bool parse_params_from_folder(const string& folder, int& cache_size, int& assoc)
{
	cache_size = -1;
 	assoc = -1;

	size_t p = folder.find("cache-size_");
	if(p == string::npos) return false;
	p += string("cache-size_").size();

	size_t q = folder.find("_assoc_",p);
	if(q == string::npos) return false;

	string cs = folder.substr(p, q-p);
	string as = folder.substr(q + string("_assoc_").size());
	try 
	{
		cache_size = stoi(cs);
	}
	catch(...)
	{
		return false;
	}
	try
	{
		assoc = stoi(as);
	}
	catch(...)
	{
		return false;
	}
	return true;
}

int main()
{
	fs:: path results_dir="results";

	ofstream csv("summary.csv");
	csv << "cache | assoc |  cycles  | ipc  | l1d_miss |  l2_miss |  l3_miss | energy\n";
	for(auto& entry : fs::directory_iterator(results_dir))
	{
		if(!entry.is_directory()) continue;

		string folder  = entry.path().filename().string();

		int cs,as;
		if(!parse_params_from_folder(folder,cs,as)) continue;
		fs::path simout = entry.path() / "sim.out";
		fs::path pstack = entry.path() / "powerstack.txt";

		long long cycles;
		double ipc, m1 , m2, m3;
		bool ok_sim = parse_sim_out(simout, cycles, ipc, m1, m2, m3);
		double energy;
		bool ok_pow = parse_energy_total_j(pstack, energy);
		
		csv << setw(5) << cs << " | "
		    << setw(5) << as <<" | ";
	
		if(ok_sim) csv << setw(8) << cycles << " | " << setw(4) << ipc << " | " 
			       << setw(8) << m1 << " | " << setw(8) << m2 << " | "
			       << setw(8) << m3 <<" | ";
		else csv << ",,,,,,,,,,,,,";
		if(ok_pow) csv << setw(6) << energy;
		else csv<<"";
		csv<<"\n";
	}
	cout << "Gata!"<<endl;
	return 0;
}
