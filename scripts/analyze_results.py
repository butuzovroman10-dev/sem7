#!/usr/bin/env python3
import os
import sys

def analyze_results():
    """Простой анализ результатов без внешних зависимостей"""
    
    try:
        # Попробуем импортировать pandas, но если нет - используем базовый Python
        try:
            import pandas as pd
            use_pandas = True
        except ImportError:
            use_pandas = False
            print("Pandas not available, using basic analysis")
        
        # Создание папки для результатов
        os.makedirs('results', exist_ok=True)
        
        # Чтение CSV файла
        filename = 'cache_performance_demo.csv'
        if not os.path.exists(filename):
            print(f"File {filename} not found!")
            return
        
        if use_pandas:
            df = pd.read_csv(filename)
            print("=== Cache Performance Analysis (Pandas) ===")
            print(f"Total test cases: {len(df)}")
            
            # Базовая статистика
            summary = df.groupby(['CacheType', 'Implementation']).agg({
                'HitRate%': 'mean',
                'OpsPerSecond': 'mean', 
                'AvgAccessTimeNs': 'mean'
            }).round(2)
            
            print("\n=== Performance Summary ===")
            print(summary)
            
            # Сравнение итеративных и рекурсивных
            iterative = df[df['Implementation'] == 'Iterative']
            recursive = df[df['Implementation'] == 'Recursive']
            
            if not iterative.empty and not recursive.empty:
                print("\n=== Iterative vs Recursive ===")
                for cache_type in df['CacheType'].unique():
                    iter_data = iterative[iterative['CacheType'] == cache_type]
                    recur_data = recursive[recursive['CacheType'] == cache_type]
                    
                    if not iter_data.empty and not recur_data.empty:
                        iter_ops = iter_data['OpsPerSecond'].mean()
                        recur_ops = recur_data['OpsPerSecond'].mean()
                        ratio = recur_ops / iter_ops if iter_ops > 0 else 0
                        
                        print(f"{cache_type}: Iterative={iter_ops:.0f}, Recursive={recur_ops:.0f}, Ratio={ratio:.3f}")
            
        else:
            # Базовый анализ без pandas
            print("=== Cache Performance Analysis (Basic) ===")
            with open(filename, 'r') as f:
                lines = f.readlines()
            
            if len(lines) < 2:
                print("No data in CSV file!")
                return
            
            headers = lines[0].strip().split(',')
            data = []
            
            for line in lines[1:]:
                values = line.strip().split(',')
                if len(values) == len(headers):
                    data.append(dict(zip(headers, values)))
            
            print(f"Total test cases: {len(data)}")
            
            # Группировка по типам кэшей
            cache_groups = {}
            for row in data:
                key = (row['CacheType'], row['Implementation'])
                if key not in cache_groups:
                    cache_groups[key] = []
                cache_groups[key].append(row)
            
            print("\n=== Performance Summary ===")
            for (cache_type, impl), tests in cache_groups.items():
                hit_rates = [float(test['HitRate%']) for test in tests]
                ops_rates = [float(test['OpsPerSecond']) for test in tests]
                
                avg_hit = sum(hit_rates) / len(hit_rates)
                avg_ops = sum(ops_rates) / len(ops_rates)
                
                print(f"{cache_type} {impl}: HitRate={avg_hit:.1f}%, Ops/sec={avg_ops:.0f}")
        
        print("\nAnalysis completed!")
        
    except Exception as e:
        print(f"Error during analysis: {e}")

if __name__ == "__main__":
    analyze_results()